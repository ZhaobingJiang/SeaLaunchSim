// SeaLaunchSim buoy hydrodynamics plugin.
//
// Vertical cylinder buoy with:
//   - partial-submergence hydrostatic buoyancy at the centre of buoyancy
//   - Morison strip drag along the submerged length
//   - Gerstner wave surface elevation + orbital velocity sampled from the
//     registered asv::Wavefield (same parameters as the 3D ocean surface)
//   - simple added-mass / linear-damping terms for a stable, well-damped float
//
// The model link origin is at the bottom centre of the cylinder; the centre of
// mass is offset along the local +Z axis (inertial pose).

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <string>

#include <gazebo/common/Events.hh>
#include <gazebo/common/Plugin.hh>
#include <gazebo/msgs/msgs.hh>
#include <gazebo/physics/physics.hh>
#include <gazebo/transport/transport.hh>
#include <ignition/math/Pose3.hh>
#include <ignition/math/Vector3.hh>

#include "asv_wave_sim_gazebo_plugins/Wavefield.hh"
#include "sealaunch_getWavefield.hh"

namespace gazebo
{
namespace
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kGravity = 9.81;
}

class SeaLaunchBuoyHydroPlugin : public ModelPlugin
{
  public: void Load(physics::ModelPtr _model, sdf::ElementPtr _sdf) override
  {
    this->model_ = _model;
    this->world_ = _model->GetWorld();

    std::string linkName = "buoy_link";
    if (_sdf && _sdf->HasElement("link_name"))
      linkName = _sdf->Get<std::string>("link_name");
    this->link_ = this->model_->GetLink(linkName);
    if (!this->link_)
      this->link_ = this->model_->GetLink();
    if (!this->link_)
    {
      gzerr << "[SeaLaunchBuoy] no link found; plugin disabled.\n";
      return;
    }

    this->ReadSdf(_sdf);
    if (this->logCsv_.empty())
    {
      const char *envLog = std::getenv("SEALAUNCH_BUOY_LOG");
      if (envLog && envLog[0] != '\0')
        this->logCsv_ = envLog;
    }
    if (!this->logCsv_.empty())
    {
      this->csv_.open(this->logCsv_.c_str(), std::ios::out | std::ios::trunc);
      if (this->csv_)
      {
        this->csv_ << "t,x_bottom,y_bottom,z_bottom,z_com,vx,vy,vz,ax,ay,az,"
                      "roll,pitch,yaw,sub_ratio,eta,buoyancy_z,drag_z,"
                      "force_x,force_y,force_z\n";
        gzmsg << "[SeaLaunchBuoy] logging to " << this->logCsv_ << "\n";
      }
    }

    const auto inertial = this->link_->GetInertial();
    this->mass_ = inertial->Mass();
    this->inertia_ = inertial->IXX();
    const double r = this->radius_;
    const double L = this->length_;
    this->addedMass_ = this->addedMassRatio_ * this->mass_;
    // Added inertia about a transverse axis for a slender cylinder, with the
    // added mass distributed along the hull.
    this->addedInertia_ = 0.5 * this->addedMass_ * (L * L / 12.0 + r * r / 4.0);

    gzmsg << "[SeaLaunchBuoy] mass=" << this->mass_
          << " kg, r=" << r << " m, L=" << L << " m, addedMass="
          << this->addedMass_ << " kg, addedInertia="
          << this->addedInertia_ << " kg*m^2\n";

    this->node_ = transport::NodePtr(new transport::Node());
    this->node_->Init(this->world_->Name());
    this->statePub_ = this->node_->Advertise<msgs::Vector3d>("buoy/state");
    // Full buoy state for the HUD. The HUD derives its telemetry base from
    // SEALAUNCH_FOLLOW_TOPIC (/gazebo/<world>/pose/info) and subscribes to
    // "<base>/buoy/telemetry/*", i.e. the world-scoped transport namespace
    // Gazebo uses for its own topics. Advertise explicit absolute names
    // under /gazebo/<world>/ so they match the HUD regardless of the
    // plugin node's own (world-name) namespace.
    const std::string telemNs =
        "/gazebo/" + this->world_->Name() + "/buoy/telemetry/";
    this->positionPub_ =
        this->node_->Advertise<msgs::Vector3d>(telemNs + "position");
    this->velocityPub_ =
        this->node_->Advertise<msgs::Vector3d>(telemNs + "velocity");
    this->accelerationPub_ =
        this->node_->Advertise<msgs::Vector3d>(telemNs + "acceleration");
    this->attitudePub_ =
        this->node_->Advertise<msgs::Vector3d>(telemNs + "attitude");
    this->auxPub_ =
        this->node_->Advertise<msgs::Vector3d>(telemNs + "aux");

    this->updateConnection_ = event::Events::ConnectWorldUpdateBegin(
        std::bind(&SeaLaunchBuoyHydroPlugin::OnUpdate, this, std::placeholders::_1));
    this->warnedNoWavefield_ = false;
  }

  public: void OnUpdate(const common::UpdateInfo &_info)
  {
    const double t = this->world_->SimTime().Double();
    this->lastSimTime_ = t;
    const auto originPose = this->link_->WorldPose();
    const auto comPose = this->link_->WorldInertialPose();
    const ignition::math::Vector3d origin = originPose.Pos();
    const ignition::math::Vector3d com = comPose.Pos();
    const ignition::math::Vector3d axis =
        originPose.Rot().RotateVector(ignition::math::Vector3d::UnitZ);
    const ignition::math::Vector3d gravity(0.0, 0.0, -kGravity);

    // ---- Wave field: surface elevation and orbital velocity -----------------
    double eta = 0.0;
    ignition::math::Vector3d vFluidCom(0, 0, 0);
    ignition::math::Vector3d vFluidOrigin(0, 0, 0);
    auto wavefield = asv::GetWavefield(this->world_);
    if (wavefield)
    {
      const auto params = wavefield->GetParameters();
      if (params && params->Number() > 0)
      {
        const double depth = asv::WavefieldSampler::ComputeDepthDirectly(
            *params, asv::Point3(com.X(), com.Y(), 0.0), t);
        if (std::isfinite(depth))
          eta = depth;
        vFluidCom = FluidVelocity(*params, com.X(), com.Y(), com.Z(), t);
        vFluidOrigin = FluidVelocity(*params, origin.X(), origin.Y(), origin.Z(), t);
      }
    }
    else if (!this->warnedNoWavefield_)
    {
      this->warnedNoWavefield_ = true;
      gzwarn << "[SeaLaunchBuoy] no registered wavefield yet; using flat water.\n";
    }

    // ---- Hydrostatic buoyancy ----------------------------------------------
    const double axisZ = std::max(axis.Z(), 0.15);
    const double bottomZ = origin.Z();
    const double topZ = origin.Z() + this->length_ * axis.Z();
    double subLength = 0.0;
    if (eta > bottomZ)
      subLength = std::min(this->length_, (eta - bottomZ) / axisZ);
    subLength = std::max(0.0, subLength);
    const double subRatio = subLength / this->length_;

    ignition::math::Vector3d force(0, 0, 0);
    ignition::math::Vector3d torque(0, 0, 0);
    double buoyancyZ = 0.0;
    if (subLength > 0.0)
    {
      const double volume = kPi * this->radius_ * this->radius_ * subLength;
      buoyancyZ = this->rho_ * kGravity * volume;
      const ignition::math::Vector3d cb =
          origin + axis * (0.5 * subLength);
      const ignition::math::Vector3d fb(0, 0, buoyancyZ);
      force += fb;
      torque += (cb - com).Cross(fb);
    }
    this->lastBuoyancyZ_ = buoyancyZ;

    // ---- Inertia / damping (small-body approximation) ----------------------
    const ignition::math::Vector3d vCom = this->link_->WorldLinearVel();
    const ignition::math::Vector3d w = this->link_->WorldAngularVel();
    const ignition::math::Vector3d aCom = this->link_->WorldLinearAccel();
    const ignition::math::Vector3d alpha = this->link_->WorldAngularAccel();

    force += -this->addedMass_ * aCom;
    torque += -this->addedInertia_ * alpha;
    force += -this->linearDamping_ * (vCom - vFluidCom);
    torque += -this->angularDamping_ * w;

    // ---- Morison strip drag along the submerged hull ------------------------
    double dragZ = 0.0;
    if (subLength > 0.01)
    {
      const int n = std::max(1, this->stripCount_);
      const double ds = subLength / n;
      const double diameter = 2.0 * this->radius_;
      for (int i = 0; i < n; ++i)
      {
        const double s = (i + 0.5) * ds;
        const ignition::math::Vector3d p = origin + axis * s;
        const ignition::math::Vector3d vPoint =
            vCom + w.Cross(p - com);
        const ignition::math::Vector3d vf = FluidVelocityAtPoint(
            wavefield, p, t, vFluidCom);
        const ignition::math::Vector3d vr = vPoint - vf;
        const double speed = vr.Length();
        if (speed < 1e-9)
          continue;
        const ignition::math::Vector3d dF =
            -0.5 * this->rho_ * this->dragCoefficient_ * diameter * ds * speed * vr;
        force += dF;
        torque += (p - com).Cross(dF);
        dragZ += dF.Z();
      }
    }

    // ---- Final safety clamps -------------------------------------------------
    const double weight = this->mass_ * kGravity;
    const double forceCap = 8.0 * weight;
    const double torqueCap = 250.0;
    force.X() = std::max(-forceCap, std::min(forceCap, force.X()));
    force.Y() = std::max(-forceCap, std::min(forceCap, force.Y()));
    force.Z() = std::max(-forceCap, std::min(forceCap, force.Z()));
    torque.X() = std::max(-torqueCap, std::min(torqueCap, torque.X()));
    torque.Y() = std::max(-torqueCap, std::min(torqueCap, torque.Y()));
    torque.Z() = std::max(-torqueCap, std::min(torqueCap, torque.Z()));

    if (force.IsFinite())
      this->link_->AddForce(force);
    if (torque.IsFinite())
      this->link_->AddTorque(torque);

    // ---- Optional high-rate CSV logging for rise/float analysis ------------
    if (this->csv_.is_open())
    {
      const ignition::math::Vector3d euler =
          this->link_->WorldPose().Rot().Euler();
      this->csv_ << t << ',' << origin.X() << ',' << origin.Y() << ','
                 << origin.Z() << ',' << com.Z() << ','
                 << vCom.X() << ',' << vCom.Y() << ',' << vCom.Z() << ','
                 << aCom.X() << ',' << aCom.Y() << ',' << aCom.Z() << ','
                 << euler.X() << ',' << euler.Y() << ',' << euler.Z() << ','
                 << subRatio << ',' << eta << ',' << buoyancyZ << ','
                 << dragZ << ',' << force.X() << ',' << force.Y() << ','
                 << force.Z() << '\n';
      if ((this->publishCounter_ % 50) == 0)
        this->csv_.flush();
    }

    // ---- Low-rate telemetry for QA (Gazebo transport) ------------------------
    // Every 10th update step (~50 Hz at the 500 Hz world step; 20-50 Hz target)
    // publish the legacy buoy/state vector plus the five full-state channels.
    this->publishCounter_++;
    if (this->publishCounter_ % 10 == 0 && this->statePub_)
    {
      const ignition::math::Vector3d euler =
          this->link_->WorldPose().Rot().Euler();
      const double rollDeg = euler.X() * 180.0 / kPi;
      const double pitchDeg = euler.Y() * 180.0 / kPi;
      const double yawDeg = euler.Z() * 180.0 / kPi;

      msgs::Vector3d msg;
      msg.set_x(com.Z());
      msg.set_y(rollDeg);
      msg.set_z(subRatio);
      this->statePub_->Publish(msg);

      // position: (x, y, z_com) world, m (x/y = link origin, z = COM height,
      // matching the CSV columns x_bottom, y_bottom, z_com).
      if (this->positionPub_)
      {
        msgs::Vector3d m;
        m.set_x(origin.X());
        m.set_y(origin.Y());
        m.set_z(com.Z());
        this->positionPub_->Publish(m);
      }
      // velocity: (vx, vy, vz) world, m/s.
      if (this->velocityPub_)
      {
        msgs::Vector3d m;
        m.set_x(vCom.X());
        m.set_y(vCom.Y());
        m.set_z(vCom.Z());
        this->velocityPub_->Publish(m);
      }
      // acceleration: (ax, ay, az) world, m/s^2 from WorldLinearAccel().
      if (this->accelerationPub_)
      {
        msgs::Vector3d m;
        m.set_x(aCom.X());
        m.set_y(aCom.Y());
        m.set_z(aCom.Z());
        this->accelerationPub_->Publish(m);
      }
      // attitude: (roll, pitch, yaw) degrees, same Euler definition as CSV.
      if (this->attitudePub_)
      {
        msgs::Vector3d m;
        m.set_x(rollDeg);
        m.set_y(pitchDeg);
        m.set_z(yawDeg);
        this->attitudePub_->Publish(m);
      }
      // aux: (sub_ratio, buoyancy_z, sim_time t).
      if (this->auxPub_)
      {
        msgs::Vector3d m;
        m.set_x(subRatio);
        m.set_y(this->lastBuoyancyZ_);
        m.set_z(this->lastSimTime_);
        this->auxPub_->Publish(m);
      }
    }
    (void)topZ;
    (void)vFluidOrigin;
    (void)dragZ;
  }

  private: ignition::math::Vector3d FluidVelocity(
      const asv::WaveParameters &_p, double _x, double _y, double _z,
      double _t) const
  {
    ignition::math::Vector3d v(0, 0, 0);
    const auto &amp = _p.Amplitude_V();
    const auto &k = _p.Wavenumber_V();
    const auto &omega = _p.AngularFrequency_V();
    const auto &phase = _p.Phase_V();
    const auto &steep = _p.Steepness_V();
    const auto &dir = _p.Direction_V();
    const size_t n = std::min({amp.size(), k.size(), omega.size(),
                               phase.size(), dir.size()});
    for (size_t i = 0; i < n; ++i)
    {
      double dx = dir[i].x();
      double dy = dir[i].y();
      const double nrm = std::sqrt(dx * dx + dy * dy);
      if (nrm < 1e-9)
      {
        dx = 1.0;
        dy = 0.0;
      }
      else
      {
        dx /= nrm;
        dy /= nrm;
      }
      const double q = steep.size() > i ? std::min(1.0, std::max(0.0, steep[i])) : 0.0;
      const double theta = k[i] * (dx * _x + dy * _y)
                           - omega[i] * _t + phase[i];
      const double a = amp[i] * q;
      // Deep-water orbital velocity decays with depth: exp(k * z), z <= 0.
      const double atten = std::exp(k[i] * std::min(0.0, _z));
      v.X() += atten * a * omega[i] * dx * std::cos(theta);
      v.Y() += atten * a * omega[i] * dy * std::cos(theta);
      v.Z() += atten * a * omega[i] * std::sin(theta);
    }
    return v;
  }

  private: ignition::math::Vector3d FluidVelocityAtPoint(
      const std::shared_ptr<const asv::Wavefield> &_wf,
      const ignition::math::Vector3d &_p, double _t,
      const ignition::math::Vector3d &_fallback) const
  {
    if (!_wf)
      return _fallback;
    const auto params = _wf->GetParameters();
    if (!params || params->Number() <= 0)
      return _fallback;
    return FluidVelocity(*params, _p.X(), _p.Y(), _p.Z(), _t);
  }

  private: void ReadSdf(const sdf::ElementPtr &_sdf)
  {
    auto read = [&_sdf](const std::string &key, double &value)
    {
      if (_sdf && _sdf->HasElement(key))
        value = _sdf->Get<double>(key);
    };
    read("radius", this->radius_);
    read("length", this->length_);
    read("rho", this->rho_);
    read("drag_coefficient", this->dragCoefficient_);
    read("added_mass_ratio", this->addedMassRatio_);
    read("linear_damping", this->linearDamping_);
    read("angular_damping", this->angularDamping_);
    if (_sdf && _sdf->HasElement("log_csv"))
      this->logCsv_ = _sdf->Get<std::string>("log_csv");
    if (_sdf && _sdf->HasElement("strip_count"))
      this->stripCount_ = _sdf->Get<int>("strip_count");
    this->radius_ = std::max(0.02, this->radius_);
    this->length_ = std::max(0.1, this->length_);
    this->rho_ = std::max(1.0, this->rho_);
  }

  private: physics::ModelPtr model_;
  private: physics::WorldPtr world_;
  private: physics::LinkPtr link_;
  private: event::ConnectionPtr updateConnection_;
  private: transport::NodePtr node_;
  private: transport::PublisherPtr statePub_;
  private: transport::PublisherPtr positionPub_;
  private: transport::PublisherPtr velocityPub_;
  private: transport::PublisherPtr accelerationPub_;
  private: transport::PublisherPtr attitudePub_;
  private: transport::PublisherPtr auxPub_;

  private: double radius_ = 0.20;
  private: double length_ = 1.0;
  private: double rho_ = 1025.0;
  private: double dragCoefficient_ = 0.9;
  private: double addedMassRatio_ = 0.5;
  private: double linearDamping_ = 25.0;
  private: double angularDamping_ = 6.0;
  private: int stripCount_ = 8;
  private: double mass_ = 0.0;
  private: double inertia_ = 0.0;
  private: double addedMass_ = 0.0;
  private: double addedInertia_ = 0.0;
  private: bool warnedNoWavefield_ = false;
  private: int publishCounter_ = 0;
  private: double lastBuoyancyZ_ = 0.0;
  private: double lastSimTime_ = 0.0;
  private: std::string logCsv_;
  private: std::ofstream csv_;
};

GZ_REGISTER_MODEL_PLUGIN(SeaLaunchBuoyHydroPlugin)
}
