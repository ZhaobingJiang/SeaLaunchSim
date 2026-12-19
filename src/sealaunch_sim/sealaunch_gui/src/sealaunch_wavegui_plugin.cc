// SeaLaunchSim Wave / Buoy HUD plugin.
//
// One Ogre 2D overlay provides:
//   * a compact 7-model wave selector (Stokes / Gerstner / swell / multi /
//     Airy / P-M (default) / JONSWAP); clicking or pressing 1-7 switches the
//     3D Gerstner wave field through /gazebo/set_wave_parameters;
//   * a compact live wave-elevation strip painted with QPainter;
//   * in buoy-rise mode (SEALAUNCH_FOLLOW_TOPIC set): a right-hand telemetry
//     panel with position / velocity / acceleration / attitude histories, and
//     a floating status card anchored to the projected buoy position.
//
// No native Qt child windows are placed over the GL viewport (those are
// unstable under WSLg / Mesa llvmpipe).  All moving graphics, including the
// embedded plots, are QPainter renderings uploaded into Ogre dynamic textures.

#include <gazebo/gui/GuiPlugin.hh>
#include <gazebo/gui/MainWindow.hh>
#include <gazebo/gui/RenderWidget.hh>
#include <gazebo/gui/GLWidget.hh>
#include <gazebo/gui/GuiIface.hh>
#include <gazebo/rendering/UserCamera.hh>
#include <gazebo/rendering/Camera.hh>
#include <gazebo/rendering/RenderingIface.hh>
#include <gazebo/rendering/Scene.hh>
#include <gazebo/transport/Node.hh>
#include <gazebo/msgs/poses_stamped.pb.h>
#include <gazebo/msgs/vector3d.pb.h>

#include <QApplication>
#include <QBrush>
#include <QColor>
#include <QDebug>
#include <QDir>
#include <QElapsedTimer>
#include <QEvent>
#include <QFileInfo>
#include <QFont>
#include <QFontMetrics>
#include <QImage>
#include <QKeyEvent>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPointF>
#include <QPolygonF>
#include <QProcess>
#include <QString>
#include <QStringList>
#include <QTimer>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <string>
#include <vector>

#include <OgreRoot.h>
#include <OgreOverlayManager.h>
#include <OgreOverlay.h>
#include <OgrePanelOverlayElement.h>
#include <OgreMaterialManager.h>
#include <OgreTechnique.h>
#include <OgrePass.h>
#include <OgreTextureManager.h>
#include <OgreTextureUnitState.h>
#include <OgreResourceGroupManager.h>
#include <OgreViewport.h>
#include <OgreHardwarePixelBuffer.h>

namespace gazebo
{
namespace
{
const char *kGroup = "SeaLaunchWaveHUD";
const double kGravity = 9.81;

struct WaveModel
{
  const char *id;
  const char *title;
  const char *group;  // "reg" or "spec"
  const char *desc;   // short category / spectrum description
  int number;
  double amplitude;
  double period;
  double dirX;
  double dirY;
  double scale;
  double angle;
  double steepness;
};

// Keep in sync with GUI_Demo_Results/scripts/make_wave_assets.py.
const WaveModel kModels[] = {
  {"stokes",   "Stokes 二阶波",   "reg",  "规则波 · 二阶非线性", 1, 0.40,  6.5, 1.00,  0.15, 1.00, 0.00, 0.45},
  {"gerstner", "Gerstner 摆线波", "reg",  "规则波 · 摆线波",     1, 0.50,  5.4, 1.00,  0.25, 1.00, 0.00, 0.85},
  {"swell",    "长涌浪",          "reg",  "规则波 · 长周期涌浪", 1, 0.58, 10.0, 0.90,  0.30, 1.00, 0.00, 0.25},
  {"multi",    "多向规则叠加",    "reg",  "规则波 · 3 分量叠加", 3, 0.30,  6.8, 1.00,  0.10, 0.75, 0.45, 0.60},
  {"airy",     "线性 Airy 波",    "reg",  "规则波 · 经典正弦波", 1, 0.28,  6.0, 1.00,  0.00, 1.00, 0.00, 0.05},
  {"pm",       "P-M 谱",          "spec", "不规则波谱 · 充分成长风浪", 3, 0.22,  8.5, 0.95, -0.25, 1.30, 0.85, 0.50},
  {"jonswap",  "JONSWAP 谱",      "spec", "不规则波谱 · γ=3.3 峰升", 3, 0.26,  7.5, 1.00,  0.20, 1.25, 0.65, 0.55},
};
const int kModelCount = 7;

// Static HUD pieces (pixels at 1388x689 GLWidget).
// 2026-12-19: brand card enlarged from 400x90 to carry the new long subtitle,
// the development unit, developers and the NezhaSim attribution (see
// GUI_Demo_Results/scripts/make_logo_brand.py, brand_wave.png 520x122).
const int kBrandW = 520, kBrandH = 122;
const int kTitleW = 92, kTitleH = 32;
const int kPillW = 96, kPillH = 32, kPillGap = 4;
const int kPanelBtnW = 78, kPanelBtnH = 32;
const int kTopH = 32;
// Dynamic pieces.
// v3 layout: narrow right-hand telemetry rail, left-hand wave-model menu
// (2-column grouped list) and a top-right switch drawer.
const int kTelemetryW = 360, kTelemetryH = 620;
const int kWaveCardW = 436, kWaveCardH = 256;
const int kWaveMenuW = 216, kWaveMenuH = 252;
const int kFollowW = 304, kFollowH = 184;
const int kCtrlW = 300, kCtrlH = 226;
// v3 anchor points (pixels at 1388x689 GLWidget).
const int kMenuX = 10, kMenuY = 140;   // below the 520×122 brand card (10+122+8)
const int kMenuPillY0 = 54;   // first pill row, relative to kMenuY
const int kMenuPillRow = 36;  // pill height + gap
const int kMenuSpecY = 184;   // spectral group pills (relative to kMenuY)

struct Sample
{
  double t = 0.0;      // simulation time, s
  double x = 0.0, y = 0.0, z = 0.0;
  double vx = 0.0, vy = 0.0, vz = 0.0;
  double ax = 0.0, ay = 0.0, az = 0.0;
  double roll = 0.0, pitch = 0.0, yaw = 0.0;
  double sub = 1.0, fb = 0.0;
  double azS = 0.0, ahS = 0.0;
};

QColor C(int r, int g, int b, int a = 255) { return QColor(r, g, b, a); }
QFont DrawFont(int px, bool bold = false)
{
  QFont f(QStringLiteral("Noto Sans CJK SC"));
  f.setPixelSize(px);
  f.setWeight(bold ? QFont::Bold : QFont::Normal);
  f.setStyleStrategy(QFont::PreferAntialias);
  return f;
}

QString Num(double v, int d = 2, bool sign = false)
{
  if (std::fabs(v) < 0.5 * std::pow(10.0, -d))
    v = 0.0;
  QString s = QString::number(v, 'f', d);
  if (sign && v >= 0.0)
    s.prepend("+");
  return s;
}

void RoundRect(QPainter &p, const QRectF &r, double rad, const QColor &fill,
               const QColor &border, int bw = 1)
{
  QPainterPath path;
  path.addRoundedRect(r, rad, rad);
  p.setPen(QPen(border, bw));
  p.setBrush(fill);
  p.drawPath(path);
}

void Dot(QPainter &p, double x, double y, double r, const QColor &c)
{
  p.setPen(Qt::NoPen);
  p.setBrush(c);
  p.drawEllipse(QPointF(x, y), r, r);
}
}  // namespace

class SeaLaunchWaveHud : public GUIPlugin
{
public:
  SeaLaunchWaveHud() : GUIPlugin()
  {
    clock_.start();
  }

  ~SeaLaunchWaveHud() override
  {
    if (qApp)
      qApp->removeEventFilter(this);
    if (overlay_)
      overlay_->hide();
  }

  void Load(sdf::ElementPtr) override
  {
    auto mw = gazebo::gui::get_main_window();
    auto rw = mw ? mw->RenderWidget() : nullptr;
    auto gl = rw ? rw->findChild<gazebo::gui::GLWidget *>() : nullptr;
    gl_ = gl;
    mw_ = mw;
    if (!gl_)
    {
      qWarning() << "SeaLaunch Wave Lab: GLWidget not found, HUD disabled.";
      return;
    }

    // Keep the GUIPlugin container hidden; everything is drawn by Ogre.
    this->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    this->setAttribute(Qt::WA_NoSystemBackground, true);
    this->setAutoFillBackground(false);
    this->setGeometry(0, 0, 0, 0);
    this->hide();
    if (mw_)
      mw_->SetLeftPaneVisibility(false);
    if (qApp)
      qApp->installEventFilter(this);

    // Optional camera tracking + buoy telemetry (50 m buoy-rise video):
    // SEALAUNCH_FOLLOW_TOPIC=/gazebo/<world>/pose/info
    const char *followTopic = std::getenv("SEALAUNCH_FOLLOW_TOPIC");
    if (followTopic && *followTopic)
    {
      follow_ = true;
      buoyMode_ = true;
      node_.reset(new gazebo::transport::Node());
      node_->Init();
      poseSub_ = node_->Subscribe(followTopic, &SeaLaunchWaveHud::OnPose, this);

      QString base = QString::fromUtf8(followTopic);
      if (base.endsWith(QStringLiteral("/pose/info")))
        base.chop(10);
      telemBase_ = base;
      const std::string b = base.toStdString();
      posSub_ = node_->Subscribe(b + "/buoy/telemetry/position",
                                 &SeaLaunchWaveHud::OnTelemPos, this);
      velSub_ = node_->Subscribe(b + "/buoy/telemetry/velocity",
                                 &SeaLaunchWaveHud::OnTelemVel, this);
      accSub_ = node_->Subscribe(b + "/buoy/telemetry/acceleration",
                                 &SeaLaunchWaveHud::OnTelemAcc, this);
      attSub_ = node_->Subscribe(b + "/buoy/telemetry/attitude",
                                 &SeaLaunchWaveHud::OnTelemAtt, this);
      auxSub_ = node_->Subscribe(b + "/buoy/telemetry/aux",
                                 &SeaLaunchWaveHud::OnTelemAux, this);
      qWarning() << "SeaLaunch Wave Lab: follow enabled on" << followTopic;
      qWarning() << "SeaLaunch Wave Lab: telemetry base" << telemBase_;
    }

    QTimer *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this]() { this->Tick(); });
    timer->start(33);

    // Default = P-M spectrum (kModels[5]); preferred regular model is Stokes 2nd.
    QTimer::singleShot(900, this, [this]() { this->ApplyModel(sel_, true); });
    QTimer::singleShot(2200, this, [this]() { this->ApplyModel(sel_, true); });
  }

  void OnPose(ConstPosesStampedPtr &_msg)
  {
    for (int i = 0; i < _msg->pose_size(); ++i)
    {
      const auto &p = _msg->pose(i);
      if (p.name() == "sealaunch_buoy")
      {
        buoyX_ = p.position().x();
        buoyY_ = p.position().y();
        buoyZ_ = p.position().z();
        haveBuoy_ = true;
        break;
      }
    }
  }

  void OnTelemPos(ConstVector3dPtr &m)
  {
    cur_.x = m->x();
    cur_.y = m->y();
    cur_.z = m->z();
    hasPos_ = true;
  }
  void OnTelemVel(ConstVector3dPtr &m)
  {
    cur_.vx = m->x();
    cur_.vy = m->y();
    cur_.vz = m->z();
    hasVel_ = true;
  }
  void OnTelemAcc(ConstVector3dPtr &m)
  {
    cur_.ax = m->x();
    cur_.ay = m->y();
    cur_.az = m->z();
    hasAcc_ = true;
  }
  void OnTelemAtt(ConstVector3dPtr &m)
  {
    cur_.roll = m->x();
    cur_.pitch = m->y();
    cur_.yaw = m->z();
    hasAtt_ = true;
  }
  void OnTelemAux(ConstVector3dPtr &m)
  {
    cur_.sub = m->x();
    cur_.fb = m->y();
    const double t = m->z();
    if (t > 0.0)
      cur_.t = t;
    hasAux_ = true;
    MaybeAddSample();
  }

protected:
  bool eventFilter(QObject *, QEvent *ev) override
  {
    if (ev->type() == QEvent::KeyPress)
    {
      auto *ke = static_cast<QKeyEvent *>(ev);
      if (!(ke->modifiers() & (Qt::ControlModifier | Qt::AltModifier |
                               Qt::MetaModifier)))
      {
        const int k = ke->key();
        if (k >= Qt::Key_1 && k < Qt::Key_1 + kModelCount)
        {
          ApplyModel(k - Qt::Key_1, true);
          return true;
        }
        if (k == Qt::Key_Tab || k == Qt::Key_P)
        {
          showSwitch_ = !showSwitch_;
          ctrlDirty_ = true;
          return true;
        }
        if (k == Qt::Key_T)
        {
          if (buoyMode_)
            TogglePanel(1);
          return true;
        }
        if (k == Qt::Key_F)
        {
          if (buoyMode_)
            TogglePanel(2);
          return true;
        }
        if (k == Qt::Key_W)
        {
          TogglePanel(3);
          return true;
        }
        if (k == Qt::Key_B)
        {
          TogglePanel(0);
          return true;
        }
        if (k == Qt::Key_C)
        {
          if (buoyMode_)
            SetCameraMode(1 - cameraMode_);
          return true;
        }
      }
    }
    if (ev->type() == QEvent::MouseButtonPress)
    {
      auto *me = static_cast<QMouseEvent *>(ev);
      if (me->button() == Qt::LeftButton)
      {
        pressPos_ = me->globalPos();
        pressValid_ = true;
      }
    }
    if (ev->type() == QEvent::MouseButtonRelease && pressValid_)
    {
      auto *me = static_cast<QMouseEvent *>(ev);
      pressValid_ = false;
      if (me->button() == Qt::LeftButton && gl_ &&
          (me->globalPos() - pressPos_).manhattanLength() < 8)
      {
        const QPoint p = gl_->mapFromGlobal(me->globalPos());
        if (showSwitch_)
        {
          const int act = HitControl(p);
          if (act == -2)
            return true;
          if (act >= 0)
          {
            HandleControlAction(act);
            return true;
          }
        }
        if (panelBtnRect_.contains(p))
        {
          showSwitch_ = !showSwitch_;
          ctrlDirty_ = true;
          return true;
        }
        const int idx = HitModel(p);
        if (idx >= 0)
          ApplyModel(idx, true);
      }
    }
    return false;
  }

private:
  QString MediaDir() const
  {
    QString dir = qEnvironmentVariable("SEALAUNCH_HUD_DIR");
    if (dir.isEmpty())
    {
      QString ws = qEnvironmentVariable("SEALAUNCH_WS");
      if (ws.isEmpty())
        ws = QStringLiteral("/root/sealaunch_ws");
      dir = ws + "/src/sealaunch_sim/sealaunch_gui/media";
    }
    return dir;
  }

  void MaybeAddSample()
  {
    if (!hasPos_ || !hasVel_ || !hasAcc_ || !hasAtt_ || !hasAux_)
      return;
    if (cur_.t <= lastT_ + 0.005)
      return;
    double dt = lastT_ > 0.0 ? cur_.t - lastT_ : 0.02;
    dt = std::max(1.0e-3, std::min(0.5, dt));
    if (hist_.empty())
    {
      // The rise world starts at simulation time 0; keep absolute sim time so
      // the HUD's "破水 t = ..." matches the CSV/Gazebo clock.
      tFirst_ = 0.0;
      aSmoothZ_ = cur_.az;
      aSmoothH_ = std::hypot(cur_.ax, cur_.ay);
      roll0_ = cur_.roll;
      pitch0_ = cur_.pitch;
      yaw0_ = cur_.yaw;
      z0_ = cur_.z;
    }
    const double alpha = 1.0 - std::exp(-dt / 0.12);
    aSmoothZ_ += alpha * (cur_.az - aSmoothZ_);
    aSmoothH_ += alpha * (std::hypot(cur_.ax, cur_.ay) - aSmoothH_);
    Sample s = cur_;
    s.azS = aSmoothZ_;
    s.ahS = aSmoothH_;
    hist_.push_back(s);
    if (hist_.size() > 6000)
      hist_.pop_front();
    if (emergeT_ < 0.0 && cur_.t - tFirst_ > 1.0 && cur_.sub < 0.985)
      emergeT_ = cur_.t;
    if (cur_.z > zMax_)
    {
      zMax_ = cur_.z;
      tZMax_ = cur_.t - tFirst_;
    }
    lastT_ = cur_.t;
    dirty_ = true;
  }

  // ---------------- Ogre resources ----------------
  void CreateDynamicMaterial(const QString &matName, const QString &texName,
                             int w, int h)
  {
    auto &tm = Ogre::TextureManager::getSingleton();
    Ogre::TexturePtr tex = tm.getByName(texName.toStdString(), "General");
    if (tex.isNull())
    {
      tex = tm.createManual(texName.toStdString(), "General",
                            Ogre::TEX_TYPE_2D, w, h, 0, Ogre::PF_A8R8G8B8,
                            Ogre::TU_DYNAMIC_WRITE_ONLY);
    }
    auto &mm = Ogre::MaterialManager::getSingleton();
    Ogre::MaterialPtr mat = mm.getByName(matName.toStdString(), "General");
    if (mat.isNull())
      mat = mm.create(matName.toStdString(), "General");
    auto *pass = mat->getTechnique(0)->getPass(0);
    pass->setLightingEnabled(false);
    pass->setDepthCheckEnabled(false);
    pass->setDepthWriteEnabled(false);
    pass->setSceneBlending(Ogre::SBT_TRANSPARENT_ALPHA);
    pass->setAlphaRejectSettings(Ogre::CMPF_ALWAYS_PASS, 0);
    if (pass->getNumTextureUnitStates() == 0)
    {
      auto *tus = pass->createTextureUnitState(texName.toStdString());
      tus->setTextureAddressingMode(Ogre::TextureUnitState::TAM_CLAMP);
      tus->setTextureFiltering(Ogre::TFO_BILINEAR);
    }
  }

  void UploadTexture(const QString &texName, const QImage &img)
  {
    auto tex = Ogre::TextureManager::getSingleton().getByName(
        texName.toStdString(), "General");
    if (tex.isNull() || tex->getBuffer().isNull())
      return;
    Ogre::PixelBox pb(tex->getWidth(), tex->getHeight(), 1,
                      Ogre::PF_A8R8G8B8,
                      const_cast<uchar *>(img.constBits()));
    tex->getBuffer()->blitFromMemory(pb);
  }

  void CreateHudMaterial(const QString &matName, const QString &texName)
  {
    Ogre::TextureManager::getSingleton().load(texName.toStdString(), kGroup);
    const Ogre::String defGroup =
        Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME;
    auto &mm = Ogre::MaterialManager::getSingleton();
    Ogre::MaterialPtr mat = mm.getByName(matName.toStdString(), defGroup);
    if (mat.isNull())
      mat = mm.create(matName.toStdString(), defGroup);
    auto *pass = mat->getTechnique(0)->getPass(0);
    pass->setLightingEnabled(false);
    pass->setDepthCheckEnabled(false);
    pass->setDepthWriteEnabled(false);
    pass->setSceneBlending(Ogre::SBT_TRANSPARENT_ALPHA);
    pass->setAlphaRejectSettings(Ogre::CMPF_ALWAYS_PASS, 0);
    if (pass->getNumTextureUnitStates() == 0)
    {
      auto *tus = pass->createTextureUnitState(texName.toStdString());
      tus->setTextureAddressingMode(Ogre::TextureUnitState::TAM_CLAMP);
      tus->setTextureFiltering(Ogre::TFO_BILINEAR);
    }
  }

  Ogre::PanelOverlayElement *CreatePanel(const char *panelName,
                                         const char *matName,
                                         int w, int h)
  {
    auto *panel = static_cast<Ogre::PanelOverlayElement *>(
        Ogre::OverlayManager::getSingleton().createOverlayElement(
            "Panel", panelName));
    panel->setMetricsMode(Ogre::GMM_PIXELS);
    panel->setPosition(0, 0);
    panel->setDimensions(w, h);
    panel->setMaterialName(matName);
    overlay_->add2D(panel);
    return panel;
  }

  void TryBuildHud()
  {
    if (hudReady_ || hudAttempted_)
      return;
    if (!Ogre::Root::getSingletonPtr())
      return;
    hudAttempted_ = true;
    const QString dir = MediaDir();
    if (!QDir(dir).exists())
    {
      qWarning() << "SeaLaunch Wave Lab: media dir not found:" << dir;
      return;
    }

    const QString titleFile =
        buoyMode_ ? "wave_title_buoy.png" : "wave_title.png";
    QStringList required;
    required << "brand_wave.png" << titleFile << "panel_btn_0.png"
             << "panel_btn_1.png";
    for (int i = 0; i < kModelCount; ++i)
    {
      required << QStringLiteral("wave_pill_%1_0.png").arg(i)
               << QStringLiteral("wave_pill_%1_1.png").arg(i);
    }
    for (const QString &f : required)
    {
      if (!QFileInfo(dir + "/" + f).exists())
      {
        qWarning() << "SeaLaunch Wave Lab: missing asset" << f;
        return;
      }
    }

    try
    {
      auto &rgm = Ogre::ResourceGroupManager::getSingleton();
      if (!rgm.resourceGroupExists(kGroup))
        rgm.createResourceGroup(kGroup, true);
      rgm.addResourceLocation(dir.toStdString(), "FileSystem", kGroup, true);
      rgm.initialiseResourceGroup(kGroup);

      overlay_ = Ogre::OverlayManager::getSingleton().create(
          "SeaLaunchWaveHUDOverlay");
      overlay_->setZOrder(650);

      CreateHudMaterial(QStringLiteral("SeaLaunchWave/BrandWave"),
                        "brand_wave.png");
      CreateHudMaterial(QStringLiteral("SeaLaunchWave/Title"),
                        titleFile);
      CreateHudMaterial(QStringLiteral("SeaLaunchWave/PanelBtn0"),
                        "panel_btn_0.png");
      CreateHudMaterial(QStringLiteral("SeaLaunchWave/PanelBtn1"),
                        "panel_btn_1.png");
      for (int i = 0; i < kModelCount; ++i)
      {
        CreateHudMaterial(QStringLiteral("SeaLaunchWave/Pill%1_0").arg(i),
                          QStringLiteral("wave_pill_%1_0.png").arg(i));
        CreateHudMaterial(QStringLiteral("SeaLaunchWave/Pill%1_1").arg(i),
                          QStringLiteral("wave_pill_%1_1.png").arg(i));
      }

      // Dynamic textures / materials (rendered by QPainter at runtime).
      CreateDynamicMaterial(QStringLiteral("SeaLaunchWave/Telemetry"),
                            QStringLiteral("SLTelemetryTex"), kTelemetryW,
                            kTelemetryH);
      CreateDynamicMaterial(QStringLiteral("SeaLaunchWave/WaveCard"),
                            QStringLiteral("SLWaveCardTex"), kWaveCardW,
                            kWaveCardH);
      CreateDynamicMaterial(QStringLiteral("SeaLaunchWave/Follow"),
                            QStringLiteral("SLFollowTex"), kFollowW, kFollowH);
      CreateDynamicMaterial(QStringLiteral("SeaLaunchWave/WaveMenu"),
                            QStringLiteral("SLWaveMenuTex"), kWaveMenuW,
                            kWaveMenuH);
      CreateDynamicMaterial(QStringLiteral("SeaLaunchWave/Control"),
                            QStringLiteral("SLCtrlTex"), kCtrlW, kCtrlH);

      brandPanel_ = CreatePanel("SLWaveBrand", "SeaLaunchWave/BrandWave",
                                kBrandW, kBrandH);
      titlePanel_ = CreatePanel("SLWaveTitle", "SeaLaunchWave/Title",
                                kTitleW, kTitleH);
      panelBtnPanel_ = CreatePanel("SLWavePanelBtn", "SeaLaunchWave/PanelBtn0",
                                   kPanelBtnW, kPanelBtnH);
      waveMenuPanel_ = CreatePanel("SLWaveMenu", "SeaLaunchWave/WaveMenu",
                                   kWaveMenuW, kWaveMenuH);
      for (int i = 0; i < kModelCount; ++i)
      {
        const QByteArray name =
            QStringLiteral("SLWavePill%1").arg(i).toStdString().c_str();
        const QByteArray mat =
            QStringLiteral("SeaLaunchWave/Pill%1_0").arg(i).toStdString().c_str();
        pillPanels_[i] = CreatePanel(name.constData(), mat.constData(),
                                     kPillW, kPillH);
      }
      telemetryPanel_ = CreatePanel("SLWaveTelemetry", "SeaLaunchWave/Telemetry",
                                    kTelemetryW, kTelemetryH);
      waveCardPanel_ = CreatePanel("SLWaveCard", "SeaLaunchWave/WaveCard",
                                   kWaveCardW, kWaveCardH);
      followPanel_ = CreatePanel("SLWaveFollow", "SeaLaunchWave/Follow",
                                 kFollowW, kFollowH);
      ctrlPanel_ = CreatePanel("SLWaveControl", "SeaLaunchWave/Control",
                               kCtrlW, kCtrlH);

      // Paint initial contents before the overlay is shown.
      QImage tmp(kTelemetryW, kTelemetryH, QImage::Format_ARGB32);
      tmp.fill(Qt::transparent);
      PaintTelemetryPlaceholder(tmp);
      UploadTexture(QStringLiteral("SLTelemetryTex"), tmp);
      QImage wimg(kWaveCardW, kWaveCardH, QImage::Format_ARGB32);
      RenderWaveCard(wimg, 0.0);
      UploadTexture(QStringLiteral("SLWaveCardTex"), wimg);
      QImage fimg(kFollowW, kFollowH, QImage::Format_ARGB32);
      fimg.fill(Qt::transparent);
      UploadTexture(QStringLiteral("SLFollowTex"), fimg);
      QImage mimg(kWaveMenuW, kWaveMenuH, QImage::Format_ARGB32);
      mimg.fill(Qt::transparent);
      RenderWaveMenu(mimg);
      UploadTexture(QStringLiteral("SLWaveMenuTex"), mimg);
      QImage cimg(kCtrlW, kCtrlH, QImage::Format_ARGB32);
      cimg.fill(Qt::transparent);
      RenderControlPanel(cimg);
      UploadTexture(QStringLiteral("SLCtrlTex"), cimg);

      telemetryPanel_->hide();
      followPanel_->hide();
      ctrlPanel_->hide();
      // v3: the left wave-model menu replaces the top-right title pill.
      titlePanel_->hide();
      overlay_->show();
      hudReady_ = true;
      qWarning() << "SeaLaunch Wave Lab: Ogre overlay ready, media =" << dir;
    }
    catch (const Ogre::Exception &e)
    {
      qWarning() << "SeaLaunch Wave Lab: overlay init failed:"
                 << e.getDescription().c_str();
    }
  }

  // ---------------- Painted components ----------------
  QColor PhaseColor() const
  {
    if (cur_.z < -1.0 && cur_.sub > 0.985)
      return C(56, 189, 248);
    if (emergeT_ >= 0.0 && cur_.t - emergeT_ < 3.0)
      return C(251, 146, 60);
    return C(52, 211, 153);
  }

  QString PhaseText() const
  {
    if (cur_.z < -1.0 && cur_.sub > 0.985)
      return QStringLiteral("水下上浮");
    if (emergeT_ >= 0.0 && cur_.t - emergeT_ < 3.0)
      return QStringLiteral("跨介质出水");
    return QStringLiteral("水面漂浮");
  }

  void PaintTelemetryPlaceholder(QImage &img)
  {
    img.fill(Qt::transparent);
    QPainter p(&img);
    p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    RoundRect(p, QRectF(1, 1, kTelemetryW - 2, kTelemetryH - 2), 14,
              C(8, 18, 33, 238), C(34, 64, 100, 235));
    p.setPen(C(226, 232, 240));
    p.setFont(DrawFont(18, true));
    p.drawText(18, 30, QStringLiteral("浮筒深释放 · 实时遥测"));
    p.setFont(DrawFont(13));
    p.setPen(C(148, 163, 184));
    p.drawText(18, 68, QStringLiteral("等待 /gazebo/<world>/buoy/telemetry/* ..."));
    p.setFont(DrawFont(11));
    p.drawText(18, 96, QStringLiteral("SEALAUNCH_FOLLOW_TOPIC 已设置。"));
    p.drawText(18, 116, QStringLiteral("若长时间无数据请检查 telemetry 主题。"));
  }

  void DrawChip(QPainter &p, int x, int y, const QString &label,
                const QString &value, const QColor &col, int valuePx = 21)
  {
    p.setPen(C(148, 163, 184));
    p.setFont(DrawFont(10));
    p.drawText(x, y, label);
    p.setPen(col);
    p.setFont(DrawFont(valuePx, true));
    p.drawText(x, y + 25, value);
  }

  struct ChartSeries
  {
    QColor color;
    std::vector<QPointF> pts;
    bool draw = false;
  };

  void DrawChart(QPainter &p, const QRectF &r, const QString &title,
                 double ymin, double ymax, double tStart, double tEnd,
                 const std::vector<ChartSeries> &series, bool xLabels,
                 bool zeroLine, double dashedT = -1.0,
                 const QString &dashLabel = QString())
  {
    const double pl = r.left() + 8.0;
    const double pr = r.right() - 46.0;
    const double pt = r.top() + 34.0;
    const double pb = r.bottom() - (xLabels ? 18.0 : 8.0);

    // Title and optional legend dots are drawn by the caller area.
    p.setPen(C(226, 232, 240));
    p.setFont(DrawFont(11.5, true));
    p.drawText(QPointF(r.left() + 12, r.top() + 18), title);

    auto Y = [&](double v)
    { return pb - (v - ymin) / (ymax - ymin) * (pb - pt); };
    auto X = [&](double t)
    { return pl + (t - tStart) / (tEnd - tStart) * (pr - pl); };

    // Horizontal grid.
    for (int i = 0; i <= 2; ++i)
    {
      const double v = ymin + (ymax - ymin) * i / 2.0;
      const double y = Y(v);
      p.setPen(QPen(C(42, 70, 105, 160), 1, i == 1 ? Qt::DashLine : Qt::SolidLine));
      p.drawLine(QPointF(pl, y), QPointF(pr, y));
      p.setPen(C(120, 146, 176));
      p.setFont(DrawFont(8.5));
      p.drawText(QRectF(pr + 4, y - 8, 40, 16), Qt::AlignLeft | Qt::AlignVCenter,
                 Num(v, 1));
    }
    if (zeroLine && ymin < 0.0 && ymax > 0.0)
    {
      p.setPen(QPen(C(148, 163, 184, 140), 1, Qt::DashLine));
      p.drawLine(QPointF(pl, Y(0.0)), QPointF(pr, Y(0.0)));
    }
    // Vertical grid + x labels.
    for (int i = 0; i <= 6; ++i)
    {
      const double t = tStart + (tEnd - tStart) * i / 6.0;
      const double x = X(t);
      p.setPen(QPen(C(42, 70, 105, 100), 1));
      p.drawLine(QPointF(x, pt), QPointF(x, pb));
      if (xLabels)
      {
        p.setPen(C(120, 146, 176));
        p.setFont(DrawFont(8.5));
        QString lab = i == 6 ? QStringLiteral("%1 s").arg(Num(t, 0))
                             : Num(t, 0);
        p.drawText(QRectF(x - 20, pb + 3, 40, 12), Qt::AlignCenter, lab);
      }
    }
    if (dashedT >= tStart && dashedT <= tEnd)
    {
      const double x = X(dashedT);
      p.setPen(QPen(C(248, 113, 113, 220), 1.2, Qt::DashLine));
      p.drawLine(QPointF(x, pt), QPointF(x, pb));
      if (!dashLabel.isEmpty())
      {
        p.setPen(C(252, 165, 165));
        p.setFont(DrawFont(8.5));
        p.drawText(QPointF(x + 4, pt + 10), dashLabel);
      }
    }

    p.save();
    p.setClipRect(QRectF(pl - 1, pt - 1, pr - pl + 2, pb - pt + 2));
    for (const auto &s : series)
    {
      if (!s.draw || s.pts.empty())
        continue;
      QPolygonF poly;
      poly.reserve(static_cast<int>(s.pts.size()));
      for (const auto &pt2 : s.pts)
        poly << QPointF(X(pt2.x()), Y(pt2.y()));
      p.setPen(QPen(s.color, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
      p.setBrush(Qt::NoBrush);
      p.drawPolyline(poly);
    }
    p.restore();

    // Current-value dots for each series.
    for (const auto &s : series)
    {
      if (!s.draw || s.pts.empty())
        continue;
      const QPointF q(X(s.pts.back().x()), Y(s.pts.back().y()));
      Dot(p, q.x(), q.y(), 3.0, s.color);
      p.setPen(QPen(C(8, 18, 33), 1.5));
      p.setBrush(Qt::NoBrush);
      p.drawEllipse(q, 3.0, 3.0);
    }
  }

  void BuildSeriesForWindow(std::vector<Sample> &out, double &tEnd)
  {
    out.clear();
    tEnd = 60.0;
    if (hist_.empty())
      return;
    const double lastRel = hist_.back().t - tFirst_;
    tEnd = std::max(60.0, lastRel + 0.5);
    const double tStart = tEnd - 60.0;
    for (const auto &s : hist_)
    {
      const double tr = s.t - tFirst_;
      if (tr + 0.5 < tStart)
        continue;
      out.push_back(s);
    }
  }

  void RenderTelemetry(QImage &img)
  {
    img.fill(Qt::transparent);
    QPainter p(&img);
    p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    const int W = img.width(), H = img.height();
    RoundRect(p, QRectF(1, 1, W - 2, H - 2), 14, C(8, 18, 33, 240),
              C(34, 64, 100, 245));

    const bool ready = !hist_.empty();
    p.setPen(C(226, 232, 240));
    p.setFont(DrawFont(16, true));
    p.drawText(14, 25, QStringLiteral("浮筒深释放 · 实时遥测"));
    p.setFont(DrawFont(8.4));
    p.setPen(C(120, 146, 176));
    p.drawText(14, 41, QStringLiteral("Gazebo 6-DOF · 世界系 · 加速度 0.12 s 低通"));

    if (!ready)
    {
      p.setFont(DrawFont(11));
      p.setPen(C(148, 163, 184));
      p.drawText(16, 80, QStringLiteral("等待遥测数据 ..."));
      p.setFont(DrawFont(9));
      p.drawText(16, 101, QStringLiteral("5 通道 50 Hz · 检查 SEALAUNCH_FOLLOW_TOPIC"));
      return;
    }

    const Sample &c = hist_.back();
    const double elapsed = c.t - tFirst_;

    // Phase badge on the first row's right.
    {
      const QColor pc = PhaseColor();
      const QString ph = PhaseText();
      QFont bf = DrawFont(10, true);
      p.setFont(bf);
      const int tw = QFontMetrics(bf).horizontalAdvance(ph);
      const QRectF br(W - 12 - tw - 20, 11, tw + 20, 24);
      RoundRect(p, br, 12, QColor(pc.red(), pc.green(), pc.blue(), 36), pc, 1);
      p.setPen(pc);
      p.drawText(br, Qt::AlignCenter, ph);
    }

    // Current-value chips, one compact row of three (fits the 360 px rail).
    DrawChip(p, 14, 60, QStringLiteral("高度 z [m]"), Num(c.z, 2),
             C(56, 189, 248), 21);
    DrawChip(p, 126, 60, QStringLiteral("垂速 v_z [m/s]"), Num(c.vz, 2, true),
             C(251, 146, 60), 21);
    DrawChip(p, 238, 60, QStringLiteral("加速度 a_z [m/s²]"), Num(c.azS, 2, true),
             C(52, 211, 153), 21);

    // Divider.
    p.setPen(QPen(C(34, 64, 100), 1));
    p.drawLine(QPointF(14, 98), QPointF(W - 14, 98));

    std::vector<Sample> win;
    double tEnd = 60.0;
    BuildSeriesForWindow(win, tEnd);
    const double tStart = tEnd - 60.0;
    const double emergeRel = emergeT_ > 0.0 ? emergeT_ - tFirst_ : -1.0;

    // Four compact charts, all inside the 620 px panel (nothing clipped).
    const double rowH = 108.0;
    const double gap = 6.0;
    const double y0 = 104.0;

    auto makeSeries = [&](const std::vector<QPointF> &pts, const QColor &col)
    {
      ChartSeries s;
      s.draw = !pts.empty();
      s.color = col;
      s.pts = pts;
      return s;
    };
    std::vector<QPointF> pz, pvz, pvh, paz, pah, proll, ppitch, pyaw;
    const size_t step = std::max<size_t>(1, win.size() / 1400);
    for (size_t i = 0; i < win.size(); i += step)
    {
      const Sample &s = win[i];
      const double tr = s.t - tFirst_;
      pz.emplace_back(tr, s.z);
      pvz.emplace_back(tr, s.vz);
      pvh.emplace_back(tr, std::hypot(s.vx, s.vy));
      paz.emplace_back(tr, s.azS);
      pah.emplace_back(tr, s.ahS);
      proll.emplace_back(tr, s.roll);
      ppitch.emplace_back(tr, s.pitch);
      pyaw.emplace_back(tr, s.yaw);
    }

    // 1. Position z.
    {
      const QRectF r(10, y0, W - 20, rowH);
      std::vector<ChartSeries> ser;
      ser.push_back(makeSeries(pz, C(56, 189, 248)));
      DrawChart(p, r, QStringLiteral("① 位移 z(t) [m]"), -52.0, 2.0, tStart,
                tEnd, ser, false, true, emergeRel, QStringLiteral("破水"));
      p.setPen(C(148, 163, 184));
      p.setFont(DrawFont(9.0));
      p.drawText(QRectF(r.right() - 114, r.top() + 5, 108, 16),
                 Qt::AlignRight, QStringLiteral("z = %1 m").arg(Num(c.z, 2)));
    }
    // 2. Velocities.
    {
      const QRectF r(10, y0 + rowH + gap, W - 20, rowH);
      std::vector<ChartSeries> ser;
      ser.push_back(makeSeries(pvz, C(251, 146, 60)));
      ser.push_back(makeSeries(pvh, C(167, 139, 250)));
      DrawChart(p, r, QStringLiteral("② 速度 [m/s]"), -1.2, 2.0,
                tStart, tEnd, ser, false, true, emergeRel, QString());
      p.setPen(C(251, 146, 60));
      p.setFont(DrawFont(8.8));
      p.drawText(QRectF(r.right() - 152, r.top() + 5, 74, 16),
                 Qt::AlignRight, QStringLiteral("v_z %1").arg(Num(c.vz, 2)));
      p.setPen(C(167, 139, 250));
      p.drawText(QRectF(r.right() - 76, r.top() + 5, 74, 16),
                 Qt::AlignRight,
                 QStringLiteral("|v_h| %1").arg(Num(std::hypot(c.vx, c.vy), 2)));
    }
    // 3. Accelerations.
    {
      const QRectF r(10, y0 + 2 * (rowH + gap), W - 20, rowH);
      std::vector<ChartSeries> ser;
      ser.push_back(makeSeries(paz, C(52, 211, 153)));
      ser.push_back(makeSeries(pah, C(251, 191, 36)));
      DrawChart(p, r, QStringLiteral("③ 加速度 [m/s²]"), -3.6, 4.6,
                tStart, tEnd, ser, false, true, emergeRel, QString());
      p.setPen(C(52, 211, 153));
      p.setFont(DrawFont(8.8));
      p.drawText(QRectF(r.right() - 152, r.top() + 5, 74, 16),
                 Qt::AlignRight, QStringLiteral("a_z %1").arg(Num(c.azS, 2)));
      p.setPen(C(251, 191, 36));
      p.drawText(QRectF(r.right() - 76, r.top() + 5, 74, 16),
                 Qt::AlignRight, QStringLiteral("|a_h| %1").arg(Num(c.ahS, 2)));
    }
    // 4. Attitude.
    {
      const QRectF r(10, y0 + 3 * (rowH + gap), W - 20, rowH);
      std::vector<ChartSeries> ser;
      ser.push_back(makeSeries(proll, C(56, 189, 248)));
      ser.push_back(makeSeries(ppitch, C(251, 146, 60)));
      ser.push_back(makeSeries(pyaw, C(167, 139, 250)));
      DrawChart(p, r, QStringLiteral("④ 姿态 [°]"), -45.0,
                45.0, tStart, tEnd, ser, true, true, emergeRel, QString());
      p.setFont(DrawFont(8.4));
      p.setPen(C(56, 189, 248));
      p.drawText(QRectF(r.right() - 196, r.top() + 5, 66, 14), Qt::AlignRight,
                 QStringLiteral("roll %1").arg(Num(c.roll, 1)));
      p.setPen(C(251, 146, 60));
      p.drawText(QRectF(r.right() - 131, r.top() + 5, 66, 14), Qt::AlignRight,
                 QStringLiteral("pitch %1").arg(Num(c.pitch, 1)));
      p.setPen(C(167, 139, 250));
      p.drawText(QRectF(r.right() - 66, r.top() + 5, 66, 14), Qt::AlignRight,
                 QStringLiteral("yaw %1").arg(Num(c.yaw, 1)));
    }

    // Footer: key transient numbers.
    p.setPen(QPen(C(34, 64, 100), 1));
    p.drawLine(QPointF(14, H - 46), QPointF(W - 14, H - 46));
    p.setFont(DrawFont(8.6));
    p.setPen(C(148, 163, 184));
    QString foot = QStringLiteral("t = %1 s").arg(Num(elapsed, 1));
    if (emergeT_ > 0.0)
      foot += QStringLiteral(" · 破水 t = %1 s").arg(Num(emergeT_ - tFirst_, 2));
    if (zMax_ > 0.0)
      foot += QStringLiteral(" · z_max = %1 m").arg(Num(zMax_, 2));
    p.drawText(QRectF(16, H - 38, W - 32, 15), Qt::AlignLeft, foot);
    p.setPen(C(120, 146, 176));
    p.setFont(DrawFont(8.2));
    p.drawText(QRectF(16, H - 21, W - 32, 14), Qt::AlignLeft,
               QStringLiteral("数据源：Gazebo 6-DOF / buoy/telemetry · 5 通道 50 Hz"));
  }

  void RenderWaveCard(QImage &img, double t)
  {
    img.fill(Qt::transparent);
    QPainter p(&img);
    p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    const int W = img.width(), H = img.height();
    RoundRect(p, QRectF(1, 1, W - 2, H - 2), 12, C(8, 18, 33, 235),
              C(34, 64, 100, 240));

    const WaveModel &m = kModels[sel_];
    const bool spec = QString::fromUtf8(m.group) == QStringLiteral("spec");
    const QColor accent = spec ? C(251, 146, 60) : C(56, 189, 248);
    RoundRect(p, QRectF(1, 13, 3, H - 26), 1.5, accent, accent, 0);

    const double w0 = 2.0 * M_PI / m.period;
    const double k0 = w0 * w0 / kGravity;
    const double lambda0 = 2.0 * M_PI / k0;
    const double dirDeg = std::atan2(m.dirY, m.dirX) * 180.0 / M_PI;
    const double spreadDeg = m.angle * 180.0 / M_PI;
    const double dlen = std::sqrt(m.dirX * m.dirX + m.dirY * m.dirY);
    const double dx = m.dirX / dlen;
    const double dy = m.dirY / dlen;

    auto waveEta = [&](double xm, double tt) -> double
    {
      double eta = 0.0;
      for (int n = 0; n < m.number; ++n)
      {
        const int kk = n - m.number / 2;
        const double sf = std::pow(m.scale, kk);
        const double a = sf * m.amplitude;
        const double k = k0 / sf;
        const double w = std::sqrt(kGravity * k);
        const double ca = std::cos(kk * m.angle);
        const double sa = std::sin(kk * m.angle);
        const double ndx = ca * dx - sa * dy;
        const double ndy = sa * dx + ca * dy;
        eta += a * std::cos(k * (ndx * xm + ndy * 0.0) - w * tt);
      }
      return eta;
    };
    auto waveHs = [&]() -> double
    {
      double s = 0.0;
      for (int n = 0; n < m.number; ++n)
      {
        const int kk = n - m.number / 2;
        const double a = std::pow(m.scale, kk) * m.amplitude;
        s += a * a;
      }
      return 2.8284271247461903 * std::sqrt(s);
    };

    // Header.
    p.setPen(C(226, 232, 240));
    p.setFont(DrawFont(12, true));
    p.drawText(15, 21, QStringLiteral("实时波面过程  η(x,t)"));
    p.setPen(C(120, 146, 176));
    p.setFont(DrawFont(8.2));
    p.drawText(QRectF(W - 170, 11, 156, 14), Qt::AlignRight,
               QStringLiteral("与 3D 海面同参数 · Gerstner 波场"));

    // Model title + category chip + live eta at buoy (x = 0).
    p.setPen(C(226, 232, 240));
    QFont tf = DrawFont(14, true);
    p.setFont(tf);
    const QString title = QString::fromUtf8(m.title);
    p.drawText(QPointF(15, 47), title);
    const int tw = QFontMetrics(tf).horizontalAdvance(title);
    QFont tagF = DrawFont(8.4);
    const QString tag = QString::fromUtf8(m.desc);
    const int tagW = QFontMetrics(tagF).horizontalAdvance(tag) + 14;
    const QRectF tagR(15 + tw + 8, 33, tagW, 19);
    RoundRect(p, tagR, 9, QColor(accent.red(), accent.green(), accent.blue(), 30),
              QColor(accent.red(), accent.green(), accent.blue(), 130), 1);
    p.setFont(tagF);
    p.setPen(accent);
    p.drawText(tagR, Qt::AlignCenter, tag);

    const double eta0 = waveEta(0.0, t);
    const QString live = QStringLiteral("η(0,t) = %1 m").arg(Num(eta0, 2, true));
    QFont lf = DrawFont(10.5, true);
    p.setFont(lf);
    const int lw = QFontMetrics(lf).horizontalAdvance(live);
    p.setPen(eta0 >= 0.0 ? C(56, 189, 248) : C(148, 197, 255));
    p.drawText(QRectF(W - 14 - lw, 34, lw, 18), Qt::AlignRight, live);

    // Parameter grid: 2 columns x 4 rows.
    QString L[4][2], V[4][2];
    auto put = [&](int r, int c, const QString &l, const QString &v)
    {
      L[r][c] = l;
      V[r][c] = v;
    };
    const QString deg = QStringLiteral("°");
    if (spec)
    {
      put(0, 0, QStringLiteral("有效波高 Hs"), QStringLiteral("%1 m").arg(Num(waveHs(), 2)));
      put(0, 1, QStringLiteral("谱峰周期 Tp"), QStringLiteral("%1 s").arg(Num(m.period, 1)));
      put(1, 0, QStringLiteral("谱峰波长 λp"), QStringLiteral("%1 m").arg(Num(lambda0, 1)));
      put(1, 1, QStringLiteral("振幅 a"), QStringLiteral("%1 m").arg(Num(m.amplitude, 2)));
      put(2, 0, QStringLiteral("谱峰尺度 scale"), Num(m.scale, 2));
      put(2, 1, QStringLiteral("方向扩散 Δθ"), QStringLiteral("%1%2").arg(Num(spreadDeg, 0), deg));
      put(3, 0, QStringLiteral("主方向"), QStringLiteral("%1%2").arg(Num(dirDeg, 1, true), deg));
      put(3, 1, QStringLiteral("陡度 S"), Num(m.steepness, 2));
    }
    else if (m.number > 1)
    {
      put(0, 0, QStringLiteral("有效波高 Hs"), QStringLiteral("%1 m").arg(Num(waveHs(), 2)));
      put(0, 1, QStringLiteral("主周期 T"), QStringLiteral("%1 s").arg(Num(m.period, 1)));
      put(1, 0, QStringLiteral("主波长 λ"), QStringLiteral("%1 m").arg(Num(lambda0, 1)));
      put(1, 1, QStringLiteral("振幅 a"), QStringLiteral("%1 m").arg(Num(m.amplitude, 2)));
      put(2, 0, QStringLiteral("方向扩散 Δθ"), QStringLiteral("±%1%2").arg(Num(spreadDeg, 0), deg));
      put(2, 1, QStringLiteral("主方向"), QStringLiteral("%1%2").arg(Num(dirDeg, 1, true), deg));
      put(3, 0, QStringLiteral("分量数 N"), QString::number(m.number));
      put(3, 1, QStringLiteral("陡度 S"), Num(m.steepness, 2));
    }
    else
    {
      put(0, 0, QStringLiteral("振幅 a"), QStringLiteral("%1 m").arg(Num(m.amplitude, 2)));
      put(0, 1, QStringLiteral("周期 T"), QStringLiteral("%1 s").arg(Num(m.period, 1)));
      put(1, 0, QStringLiteral("波长 λ"), QStringLiteral("%1 m").arg(Num(lambda0, 1)));
      put(1, 1, QStringLiteral("波高 H"), QStringLiteral("%1 m").arg(Num(2.0 * m.amplitude, 2)));
      put(2, 0, QStringLiteral("主方向"), QStringLiteral("%1%2").arg(Num(dirDeg, 1, true), deg));
      put(2, 1, QStringLiteral("陡度 S"), Num(m.steepness, 2));
      put(3, 0, QStringLiteral("分量数 N"), QString::number(m.number));
      put(3, 1, QStringLiteral("相位 φ"), QStringLiteral("0.00%1").arg(deg));
    }
    const int rowY[4] = {77, 101, 125, 149};
    for (int r = 0; r < 4; ++r)
    {
      p.setFont(DrawFont(8.8));
      p.setPen(C(148, 163, 184));
      p.drawText(QPointF(15, rowY[r]), L[r][0]);
      p.drawText(QPointF(224, rowY[r]), L[r][1]);
      p.setFont(DrawFont(10.6, true));
      p.setPen(C(226, 232, 240));
      p.drawText(QRectF(100, rowY[r] - 11, 108, 14), Qt::AlignRight, V[r][0]);
      p.drawText(QRectF(306, rowY[r] - 11, 110, 14), Qt::AlignRight, V[r][1]);
    }

    // Compact wave strip: x in [-40, 40] m, eta in [-0.9, 0.9] m.
    const double pl = 42.0, pr = W - 34.0, pt = 170.0, pb = 222.0;
    const double mid = 0.5 * (pt + pb);
    p.setPen(QPen(C(42, 70, 105, 180), 1));
    p.drawLine(QPointF(pl, pt), QPointF(pl, pb));
    p.drawLine(QPointF(pr, pt), QPointF(pr, pb));
    p.setPen(QPen(C(148, 163, 184, 105), 1, Qt::DashLine));
    p.drawLine(QPointF(pl, mid), QPointF(pr, mid));
    p.setPen(C(120, 146, 176));
    p.setFont(DrawFont(7.6));
    p.drawText(QRectF(4, pt - 5, 34, 12), Qt::AlignRight, QStringLiteral("+0.9"));
    p.drawText(QRectF(4, mid - 5, 34, 12), Qt::AlignRight, QStringLiteral("0"));
    p.drawText(QRectF(4, pb - 7, 34, 12), Qt::AlignRight, QStringLiteral("-0.9"));
    p.drawText(QRectF(pl, pb + 3, 60, 12), Qt::AlignLeft, QStringLiteral("-40 m"));
    p.drawText(QRectF(pr - 60, pb + 3, 60, 12), Qt::AlignRight, QStringLiteral("+40 m"));

    const int bars = 150;
    const double scaleY = (pb - pt) * 0.5 / 0.9;
    for (int i = 0; i < bars; ++i)
    {
      const double u = static_cast<double>(i) / (bars - 1);
      const double xm = (u * 2.0 - 1.0) * 40.0;
      const double eta = std::max(-0.88, std::min(0.88, waveEta(xm, t)));
      const double bx = pl + (pr - pl) * u;
      const double hgt = std::max(1.0, std::fabs(eta) * scaleY);
      const double by = eta >= 0.0 ? mid - hgt : mid;
      p.setPen(Qt::NoPen);
      p.setBrush(C(56, 189, 248, 225));
      p.drawRect(QRectF(bx - 1.0, by, 2.0, hgt));
    }

    p.setPen(C(120, 146, 176));
    p.setFont(DrawFont(7.8));
    p.drawText(15, H - 8,
               QStringLiteral("键 1–7 或左侧模型列表切换 · 与 3D 海面实时同步"));
  }

  void RenderFollowCard(QImage &img, bool arrowLeft, int arrowSide)
  {
    img.fill(Qt::transparent);
    QPainter p(&img);
    p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    const int W = img.width(), H = img.height();
    const QColor pc = PhaseColor();
    const QColor bg = C(8, 18, 33, 238);
    const QColor edge = C(56, 105, 150, 240);
    const double x0 = arrowLeft ? 10.0 : 2.0;
    const double rw = W - 12.0;

    // Arrow (tip points at the buoy).
    QPolygonF tri;
    if (arrowLeft)
    {
      tri << QPointF(1, H * 0.5) << QPointF(12, H * 0.5 - 9)
          << QPointF(12, H * 0.5 + 9);
    }
    else
    {
      tri << QPointF(W - 1, H * 0.5) << QPointF(W - 12, H * 0.5 - 9)
          << QPointF(W - 12, H * 0.5 + 9);
    }
    p.setPen(QPen(pc, 1.5));
    p.setBrush(bg);
    p.drawPolygon(tri);
    RoundRect(p, QRectF(x0, 1, rw, H - 2), 12, bg, edge, 1.3);
    // Accent bar on the card's leading edge.
    RoundRect(p, QRectF(x0 + 1, 13, 3, H - 26), 1.5, pc, pc);

    const QColor tx(226, 232, 240), mut(148, 163, 184);
    // Title + phase badge.
    p.setPen(tx);
    p.setFont(DrawFont(12, true));
    p.drawText(QPointF(x0 + 14, 23), QStringLiteral("浮筒实时状态"));
    {
      const QString ph = PhaseText();
      QFont bf = DrawFont(9.5, true);
      const int tw = QFontMetrics(bf).horizontalAdvance(ph);
      const QRectF br(W - 14 - tw - 18, 8, tw + 18, 21);
      RoundRect(p, br, 10, QColor(pc.red(), pc.green(), pc.blue(), 38), pc, 1);
      p.setPen(pc);
      p.setFont(bf);
      p.drawText(br, Qt::AlignCenter, ph);
    }

    // Row 1: z / v_z.
    const double l1 = x0 + 14, c2 = x0 + rw * 0.52;
    p.setPen(mut);
    p.setFont(DrawFont(8.5));
    p.drawText(QPointF(l1, 43), QStringLiteral("高度 z [m]"));
    p.drawText(QPointF(c2, 43), QStringLiteral("垂速 v_z [m/s]"));
    p.setFont(DrawFont(20, true));
    p.setPen(C(56, 189, 248));
    p.drawText(QPointF(l1, 63), Num(cur_.z, 3, true));
    p.setPen(C(251, 146, 60));
    p.drawText(QPointF(c2, 63), Num(cur_.vz, 2, true));

    // Row 2: a_z / sub.
    p.setPen(mut);
    p.setFont(DrawFont(8.5));
    p.drawText(QPointF(l1, 84), QStringLiteral("垂加速 a_z [m/s²]"));
    p.drawText(QPointF(c2, 84), QStringLiteral("浸没比 sub"));
    p.setFont(DrawFont(18, true));
    p.setPen(C(52, 211, 153));
    p.drawText(QPointF(l1, 103), Num(aSmoothZ_, 2, true));
    p.setPen(C(167, 139, 250));
    p.drawText(QPointF(c2, 103), QStringLiteral("%1 %").arg(Num(cur_.sub * 100.0, 1)));

    // Row 3: attitude.
    p.setPen(mut);
    p.setFont(DrawFont(8.5));
    p.drawText(QPointF(l1, 122), QStringLiteral("姿态 roll / pitch / yaw [°]"));
    p.setPen(tx);
    p.setFont(DrawFont(11));
    p.drawText(QPointF(l1, 138),
               QStringLiteral("%1 / %2 / %3")
                   .arg(Num(cur_.roll, 1), Num(cur_.pitch, 1), Num(cur_.yaw, 1)));

    // Water / air split + buoyancy.
    const double sub = std::max(0.0, std::min(1.0, cur_.sub));
    p.setPen(mut);
    p.setFont(DrawFont(8.5));
    p.drawText(QPointF(l1, 154),
               QStringLiteral("水下 %1 % · 浮力 %2 kN")
                   .arg(Num(sub * 100.0, 0), Num(cur_.fb / 1000.0, 2)));
    p.setPen(C(251, 146, 60));
    p.drawText(QRectF(W - 112, 143, 98, 12), Qt::AlignRight,
               QStringLiteral("水上 %1 %").arg(Num((1.0 - sub) * 100.0, 0)));
    // Split bar.
    const QRectF bar(x0 + 14, 160, rw - 28, 10);
    RoundRect(p, bar, 5, C(14, 32, 52), C(34, 64, 100), 1);
    p.save();
    QPainterPath clip;
    clip.addRoundedRect(bar.adjusted(1, 1, -1, -1), 4, 4);
    p.setClipPath(clip);
    p.setPen(Qt::NoPen);
    p.setBrush(C(56, 189, 248, 230));
    p.drawRect(QRectF(bar.left() + 1, bar.top() + 1, (bar.width() - 2) * sub,
                      bar.height() - 2));
    p.setBrush(C(251, 146, 60, 230));
    p.drawRect(QRectF(bar.left() + 1 + (bar.width() - 2) * sub,
                      bar.top() + 1, (bar.width() - 2) * (1.0 - sub),
                      bar.height() - 2));
    p.restore();
  }

  // v3: left-hand wave-model menu.  It replaces the single top-right pill row
  // of v2; pills are still the same static assets, placed in 2 columns with
  // 规则波 / 不规则波谱 group captions painted by QPainter.
  void RenderWaveMenu(QImage &img)
  {
    img.fill(Qt::transparent);
    QPainter p(&img);
    p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    const int W = img.width(), H = img.height();
    RoundRect(p, QRectF(1, 1, W - 2, H - 2), 12, C(8, 18, 33, 235),
              C(34, 64, 100, 240));
    const QColor accent = C(56, 189, 248);
    RoundRect(p, QRectF(1, 13, 3, H - 26), 1.5, accent, accent, 0);

    p.setPen(C(226, 232, 240));
    p.setFont(DrawFont(13, true));
    p.drawText(QPointF(15, 24), QStringLiteral("波浪模型"));
    p.setPen(C(120, 146, 176));
    p.setFont(DrawFont(8.4));
    p.drawText(QRectF(W - 64, 12, 50, 14), Qt::AlignRight,
               QStringLiteral("键 1–7"));

    p.setPen(C(56, 189, 248));
    p.setFont(DrawFont(9));
    p.drawText(QPointF(15, 47), QStringLiteral("规则波"));
    p.setPen(C(251, 146, 60));
    p.drawText(QPointF(115, 47), QStringLiteral("不规则波谱"));

    // Current-selection readout in the free space under the 2 spectral pills.
    p.setPen(C(120, 146, 176));
    p.setFont(DrawFont(8.4));
    p.drawText(QPointF(115, 140), QStringLiteral("当前波型"));
    p.setPen(C(226, 232, 240));
    p.setFont(DrawFont(10.2, true));
    p.drawText(QRectF(115, 145, 94, 16), Qt::AlignLeft | Qt::AlignVCenter,
               QString::fromUtf8(kModels[sel_].title));

    p.setPen(C(120, 146, 176));
    p.setFont(DrawFont(8.2));
    p.drawText(15, H - 9,
               QStringLiteral("点击胶囊切换 · 3D 海面同参数联动"));
  }

  void RenderControlPanel(QImage &img)
  {
    img.fill(Qt::transparent);
    QPainter p(&img);
    p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    const int W = img.width(), H = img.height();
    RoundRect(p, QRectF(1, 1, W - 2, H - 2), 12, C(8, 18, 33, 242),
              C(34, 64, 100, 245));

    p.setPen(C(226, 232, 240));
    p.setFont(DrawFont(14, true));
    p.drawText(QPointF(16, 25), QStringLiteral("面板开关"));
    p.setPen(C(120, 146, 176));
    p.setFont(DrawFont(8.5));
    p.drawText(QRectF(W - 76, 17, 48, 14), Qt::AlignRight, QStringLiteral("Tab / P"));
    p.setFont(DrawFont(13, true));
    p.setPen(C(148, 163, 184));
    p.drawText(QRectF(W - 32, 8, 24, 20), Qt::AlignCenter, QStringLiteral("×"));
    p.setPen(QPen(C(34, 64, 100), 1));
    p.drawLine(QPointF(14, 38), QPointF(W - 14, 38));

    struct Row { const char *label; const char *key; bool on; bool enabled; };
    const Row rows[4] = {
        {"遥测曲线", "T", showTelemetry_, buoyMode_},
        {"浮筒状态卡", "F", showFollow_, buoyMode_},
        {"实时波面与参数", "W", showWave_, true},
        {"品牌标题", "B", showBrand_, true},
    };
    for (int i = 0; i < 4; ++i)
    {
      const double y = 44.0 + i * 30.0;
      const bool on = rows[i].on;
      const bool en = rows[i].enabled;
      const QRectF cb(16, y + 2, 18, 18);
      RoundRect(p, cb, 5, (on && en) ? C(14, 116, 144, 255) : C(15, 30, 48),
                (on && en) ? C(56, 189, 248) : C(52, 72, 96), 1.2);
      if (on && en)
      {
        p.setPen(QPen(C(240, 249, 255), 2.2));
        p.drawLine(QPointF(20, y + 11), QPointF(24, y + 15));
        p.drawLine(QPointF(24, y + 15), QPointF(31, y + 7));
      }
      p.setFont(DrawFont(11.2, on && en));
      p.setPen(en ? (on ? C(226, 232, 240) : C(148, 163, 184)) : C(90, 106, 128));
      p.drawText(QPointF(44, y + 16), QString::fromUtf8(rows[i].label));
      p.setFont(DrawFont(8.4));
      if (!en)
      {
        p.setPen(C(90, 106, 128));
        p.drawText(QRectF(W - 124, y + 4, 86, 14), Qt::AlignRight,
                   QStringLiteral("仅浮筒场景"));
      }
      else
      {
        p.setPen(C(120, 146, 176));
        p.drawText(QRectF(W - 30, y + 4, 18, 14), Qt::AlignRight,
                   QString::fromUtf8(rows[i].key));
      }
    }

    p.setPen(QPen(C(34, 64, 100), 1));
    p.drawLine(QPointF(14, 166), QPointF(W - 14, 166));
    p.setFont(DrawFont(10));
    p.setPen(C(148, 163, 184));
    p.drawText(QPointF(16, 186), QStringLiteral("相机"));
    for (int b = 0; b < 2; ++b)
    {
      const bool active = cameraMode_ == b;
      const bool en = buoyMode_;
      const QRectF br(58 + b * 96, 170, 90, 24);
      const QColor fill = !en ? C(15, 30, 48)
                              : (active ? C(14, 116, 144, 255) : C(17, 34, 54, 240));
      const QColor edge = !en ? C(40, 56, 76)
                              : (active ? C(56, 189, 248) : C(48, 80, 116));
      RoundRect(p, br, 7, fill, edge, 1.2);
      p.setFont(DrawFont(9.4, active));
      p.setPen(!en ? C(90, 106, 128)
                   : (active ? C(240, 249, 255) : C(203, 213, 225)));
      p.drawText(br, Qt::AlignCenter,
                 b == 0 ? QStringLiteral("固定广角") : QStringLiteral("相机跟拍"));
    }
    p.setFont(DrawFont(8.2));
    p.setPen(C(120, 146, 176));
    p.drawText(QRectF(W - 30, 175, 18, 14), Qt::AlignRight, QStringLiteral("C"));
    p.drawText(15, H - 10,
               QStringLiteral("T / F / W / B 显隐 · C 相机 · 1–7 波型"));
  }

  // ---------------- Layout / interaction ----------------
  void PositionControl()
  {
    if (!ctrlPanel_)
      return;
    // v3: the switch panel is a drawer hanging from the top-right “面板” button.
    const int W = (gl_ ? gl_->width() : hudW_);
    ctrlX_ = W - 12 - kCtrlW;
    ctrlY_ = 50;
    ctrlPanel_->setPosition(ctrlX_, ctrlY_);
  }

  void ApplyOverlayLayout()
  {
    if (!brandPanel_ || !waveMenuPanel_)
      return;
    const int W = gl_->width();
    const int H = gl_->height();
    hudW_ = W;
    hudH_ = H;

    brandPanel_->setPosition(8, 10);

    // Left column: wave-model menu under the brand.  Pills are laid out in
    // two columns: 规则波 (5 pills, 3 rows left-to-right) then 不规则波谱
    // (2 pills) in the last row.
    waveMenuPanel_->setPosition(kMenuX, kMenuY);
    for (int i = 0; i < kModelCount; ++i)
    {
      int px, py;
      if (i < 5)
      {
        px = kMenuX + 2 + (i % 2) * 100;
        py = kMenuY + kMenuPillY0 + (i / 2) * kMenuPillRow;
      }
      else
      {
        px = kMenuX + 2 + (i - 5) * 100;
        py = kMenuY + kMenuSpecY;
      }
      pillPanels_[i]->setPosition(px, py);
      pillRect_[i] = QRect(px, py, kPillW, kPillH);
    }

    // Top-right: the 面板 button (its drawer opens right below it).
    const int btnX = W - 12 - kPanelBtnW;
    panelBtnPanel_->setPosition(btnX, 10);
    panelBtnRect_ = QRect(btnX, 10, kPanelBtnW, kPanelBtnH);

    waveCardPanel_->setPosition(14, H - 12 - kWaveCardH);
    if (buoyMode_)
      telemetryPanel_->setPosition(W - 12 - kTelemetryW, 54);
    followPanel_->setPosition(12, 58);
    PositionControl();
  }

  int HitModel(const QPoint &p) const
  {
    for (int i = 0; i < kModelCount; ++i)
    {
      if (pillRect_[i].contains(p))
        return i;
    }
    return -1;
  }

  int HitControl(const QPoint &p) const
  {
    if (!showSwitch_)
      return -1;
    const int lx = p.x() - ctrlX_;
    const int ly = p.y() - ctrlY_;
    if (lx < 0 || ly < 0 || lx >= kCtrlW || ly >= kCtrlH)
      return -1;
    if (lx >= kCtrlW - 38 && ly <= 32)
      return 6;  // close
    static const int map[4] = {1, 2, 3, 0};  // rows: telemetry, follow, wave, brand
    for (int i = 0; i < 4; ++i)
    {
      const int y = 44 + i * 30;
      if (ly >= y - 2 && ly < y + 25 && lx >= 8 && lx <= kCtrlW - 8)
        return map[i];
    }
    if (ly >= 168 && ly <= 198)
    {
      if (lx >= 56 && lx <= 150)
        return 4;  // fixed wide
      if (lx >= 154 && lx <= 250)
        return 5;  // follow
    }
    return -2;  // inside panel: consume but no action
  }

  void TogglePanel(int which)
  {
    if (which == 1)
    {
      if (!buoyMode_)
        return;
      showTelemetry_ = !showTelemetry_;
      dirty_ = true;
    }
    else if (which == 2)
    {
      if (!buoyMode_)
        return;
      showFollow_ = !showFollow_;
    }
    else if (which == 3)
      showWave_ = !showWave_;
    else if (which == 0)
      showBrand_ = !showBrand_;
    ctrlDirty_ = true;
  }

  void SetCameraMode(int m)
  {
    if (m < 0 || m > 1 || cameraMode_ == m)
      return;
    cameraMode_ = m;
    cameraSet_ = false;
    PositionControl();
    ctrlDirty_ = true;
  }

  void HandleControlAction(int act)
  {
    if (act == 6)
    {
      showSwitch_ = false;
      ctrlDirty_ = true;
      return;
    }
    if (act == 4)
    {
      if (buoyMode_)
        SetCameraMode(0);
      return;
    }
    if (act == 5)
    {
      if (buoyMode_)
        SetCameraMode(1);
      return;
    }
    if (act >= 0 && act <= 3)
      TogglePanel(act);
  }

  void RefreshMaterials()
  {
    for (int i = 0; i < kModelCount; ++i)
    {
      const QString mat = QStringLiteral("SeaLaunchWave/Pill%1_%2")
                              .arg(i)
                              .arg(i == sel_ ? 1 : 0);
      pillPanels_[i]->setMaterialName(mat.toStdString());
    }
    if (panelBtnPanel_)
      panelBtnPanel_->setMaterialName(
          showSwitch_ ? "SeaLaunchWave/PanelBtn1" : "SeaLaunchWave/PanelBtn0");
    panelBtnShown_ = showSwitch_;
  }

  void CallService()
  {
    const WaveModel &m = kModels[sel_];
    char buf[768];
    std::snprintf(buf, sizeof(buf),
                  "rosservice call /gazebo/set_wave_parameters "
                  "'{number: %d, amplitude: %.4f, period: %.4f, "
                  "direction: {x: %.4f, y: %.4f}, scale: %.4f, "
                  "angle: %.4f, steepness: %.4f}' "
                  ">> /tmp/sealaunch_wave_service.log 2>&1",
                  m.number, m.amplitude, m.period, m.dirX, m.dirY, m.scale,
                  m.angle, m.steepness);
    QProcess::startDetached(QStringLiteral("/bin/bash"),
                            {QStringLiteral("-lc"), QString::fromUtf8(buf)});
  }

  void ApplyModel(int idx, bool callService)
  {
    if (idx < 0 || idx >= kModelCount)
      return;
    sel_ = idx;
    t0ms_ = clock_.elapsed();
    menuDirty_ = true;
    RefreshMaterials();
    if (callService)
      CallService();
  }

  // ---------------- Camera ----------------
  // v3: restore the EARLIEST display effect (2026-12-19 morning videos).
  //   mode 0 — 固定广角: a world-fixed camera at (-4.5, -4.5, 0.50) that only
  //            turns to look at the buoy.  This is exactly the old Gazebo
  //            <track_visual static> framing of the first 62 s rise video: the
  //            buoy is a small silhouette at -50 m, grows while it rises and
  //            the island / sky / horizon framing at the surface is unchanged.
  //   mode 1 — 相机跟拍: the same offset carried with the buoy
  //            (buoy + (-4.5, -4.5, +0.50)) looking at its origin; it keeps the
  //            earliest near-surface follow framing centred for the whole rise.
  //            The camera height is clamped to the original 0.50 m eye level so
  //            that it never dips below the waves while the buoy floats (the
  //            earliest follow clip is shot from exactly that height).
  // No depth-dependent sky or background switching and no close-up / left-bias
  // reframing: the scene keeps the bright SkyX underwater look of the first videos.
  void UpdateCamera(gazebo::rendering::UserCamera *cam, double bx, double by,
                    double bz)
  {
    if (!cam || !cam->OgreViewport())
      return;
    ignition::math::Vector3d pos, target;
    if (cameraMode_ == 0)
    {
      pos = ignition::math::Vector3d(-4.5, -4.5, 0.50);
      target = ignition::math::Vector3d(bx, by, bz);
    }
    else
    {
      // Follow the buoy with the original wide-angle offset; keep the old
      // 0.50 m eye height so the camera stays above the surface when floating.
      const double camZ = std::max(0.50, bz + 0.50);
      pos = ignition::math::Vector3d(bx - 4.5, by - 4.5, camZ);
      target = ignition::math::Vector3d(bx, by, bz);
    }
    ignition::math::Vector3d dir = target - pos;
    dir.Normalize();
    const double yaw = std::atan2(dir.Y(), dir.X());
    const double pitch = -std::asin(dir.Z());
    cam->SetWorldPose(ignition::math::Pose3d(
        pos, ignition::math::Quaterniond(0.0, pitch, yaw)));
  }

  // ---------------- Per-frame update ----------------
  void Tick()
  {
    if (this->isVisible())
    {
      this->setGeometry(0, 0, 0, 0);
      this->hide();
    }
    auto mw = gazebo::gui::get_main_window();
    auto rw = mw ? mw->RenderWidget() : nullptr;
    auto gl = rw ? rw->findChild<gazebo::gui::GLWidget *>() : nullptr;
    if (!gl)
      return;
    gl_ = gl;
    mw_ = mw;
    const int W = gl->width();
    const int H = gl->height();
    if (W <= 0 || H <= 0)
      return;
    ++ticks_;
    if (ticks_ == 8 || ticks_ == 24 || ticks_ == 48)
    {
      if (mw_)
        mw_->SetLeftPaneVisibility(false);
    }
    if (!hudReady_)
      TryBuildHud();
    if (hudReady_ && (W != hudW_ || H != hudH_))
      ApplyOverlayLayout();

    auto cam = gazebo::gui::get_active_camera();
    if (cam && cam->OgreViewport())
      cam->OgreViewport()->setOverlaysEnabled(true);

    // 1) Camera first, so Camera::Project below is in the current frame.
    if (follow_ && cam)
    {
      if (haveBuoy_)
      {
        UpdateCamera(cam.get(), buoyX_, buoyY_, buoyZ_);
        cameraSet_ = true;
      }
      else if (!cameraSet_)
      {
        // Start deep (the rise scene releases the buoy at z = -50 m) before
        // /pose/info has delivered its first message.
        UpdateCamera(cam.get(), 0.0, 0.0, -50.0);
        cameraSet_ = true;
      }
    }

    if (!hudReady_)
      return;
    overlay_->show();

    if (waveMenuPanel_ && menuDirty_)
    {
      QImage mimg(kWaveMenuW, kWaveMenuH, QImage::Format_ARGB32);
      mimg.fill(Qt::transparent);
      RenderWaveMenu(mimg);
      UploadTexture(QStringLiteral("SLWaveMenuTex"), mimg);
      menuDirty_ = false;
    }

    if (brandPanel_)
    {
      if (showBrand_)
        brandPanel_->show();
      else
        brandPanel_->hide();
    }
    if (waveCardPanel_)
    {
      if (showWave_)
        waveCardPanel_->show();
      else
        waveCardPanel_->hide();
    }
    if (telemetryPanel_)
    {
      if (buoyMode_ && showTelemetry_)
        telemetryPanel_->show();
      else
        telemetryPanel_->hide();
    }
    if (panelBtnPanel_ && panelBtnShown_ != showSwitch_)
    {
      panelBtnPanel_->setMaterialName(
          showSwitch_ ? "SeaLaunchWave/PanelBtn1" : "SeaLaunchWave/PanelBtn0");
      panelBtnShown_ = showSwitch_;
    }
    if (ctrlPanel_)
    {
      if (showSwitch_)
      {
        if (ctrlDirty_)
        {
          QImage cimg(kCtrlW, kCtrlH, QImage::Format_ARGB32);
          cimg.fill(Qt::transparent);
          RenderControlPanel(cimg);
          UploadTexture(QStringLiteral("SLCtrlTex"), cimg);
          ctrlDirty_ = false;
        }
        ctrlPanel_->show();
      }
      else
      {
        ctrlPanel_->hide();
      }
    }

    const double wallT = (clock_.elapsed() - t0ms_) / 1000.0;
    // In buoy mode the 3D Gerstner field advances with Gazebo simulation time;
    // using the same clock keeps the HUD wave strip phase-locked with the 3D
    // surface.  In wave-lab mode (no telemetry) fall back to wall time.
    const double waveT = (!hist_.empty() ? cur_.t : wallT);

    // 2) Wave strip with parameters (about 15 fps).
    if (showWave_ && ticks_ % 2 == 0)
    {
      QImage wimg(kWaveCardW, kWaveCardH, QImage::Format_ARGB32);
      RenderWaveCard(wimg, waveT);
      UploadTexture(QStringLiteral("SLWaveCardTex"), wimg);
    }

    // 3) Telemetry panel.
    if (buoyMode_ && showTelemetry_ && !hist_.empty())
    {
      if (dirty_ || ticks_ % 3 == 0)
      {
        QImage timg(kTelemetryW, kTelemetryH, QImage::Format_ARGB32);
        RenderTelemetry(timg);
        UploadTexture(QStringLiteral("SLTelemetryTex"), timg);
        dirty_ = false;
      }
    }

    // 4) Follower card anchored to the projected buoy position (smoothed).
    if (buoyMode_ && showFollow_ && !hist_.empty())
    {
      if (ticks_ % 2 == 0)
      {
        double tx = W * 0.5, ty = H * 0.45;
        if (cam && cam->OgreViewport())
        {
          const auto sp = cam->Project(ignition::math::Vector3d(
              buoyX_, buoyY_, buoyZ_ + 0.25));
          tx = static_cast<double>(sp.X());
          ty = static_cast<double>(sp.Y());
        }
        if (!hasFollowerPos_)
        {
          followSX_ = tx;
          followSY_ = ty;
          hasFollowerPos_ = true;
        }
        else
        {
          followSX_ += 0.30 * (tx - followSX_);
          followSY_ += 0.30 * (ty - followSY_);
        }
        // Prefer placing the card to the LEFT of the buoy.  followLeft_ means
        // "arrow points left", i.e. the card sits to the right of the buoy.
        const bool cardOnRight = (followSX_ - 54.0 - kFollowW < 16.0);
        followLeft_ = cardOnRight;
        double cardX = cardOnRight ? followSX_ + 54.0
                                   : followSX_ - kFollowW - 54.0;
        const double waveTop = H - 12.0 - kWaveCardH;
        const double maxY =
            (showWave_ ? waveTop : static_cast<double>(H - 110)) -
            kFollowH - 10.0;
        double cardY = followSY_ - kFollowH * 0.5 - 10.0;
        cardX = std::max(6.0, std::min(cardX, static_cast<double>(W - kFollowW - 6)));
        cardY = std::max(108.0, std::min(cardY, maxY));
        followPanel_->setPosition(static_cast<int>(cardX),
                                  static_cast<int>(cardY));
        followPanel_->show();
        QImage fimg(kFollowW, kFollowH, QImage::Format_ARGB32);
        RenderFollowCard(fimg, followLeft_, followLeft_ ? 0 : 1);
        UploadTexture(QStringLiteral("SLFollowTex"), fimg);
      }
    }
    else if (followPanel_)
    {
      followPanel_->hide();
    }
  }

private:
  gazebo::gui::GLWidget *gl_ = nullptr;
  gazebo::gui::MainWindow *mw_ = nullptr;
  Ogre::Overlay *overlay_ = nullptr;
  Ogre::PanelOverlayElement *brandPanel_ = nullptr;
  Ogre::PanelOverlayElement *titlePanel_ = nullptr;  // hidden in v3
  Ogre::PanelOverlayElement *waveMenuPanel_ = nullptr;
  Ogre::PanelOverlayElement *panelBtnPanel_ = nullptr;
  Ogre::PanelOverlayElement *pillPanels_[kModelCount] = {nullptr};
  Ogre::PanelOverlayElement *telemetryPanel_ = nullptr;
  Ogre::PanelOverlayElement *waveCardPanel_ = nullptr;
  Ogre::PanelOverlayElement *followPanel_ = nullptr;
  Ogre::PanelOverlayElement *ctrlPanel_ = nullptr;
  QRect pillRect_[kModelCount];
  QRect panelBtnRect_;
  int ctrlX_ = 34;
  int ctrlY_ = 182;
  bool showBrand_ = true;
  bool showTelemetry_ = true;
  bool showFollow_ = true;
  bool showWave_ = true;
  bool showSwitch_ = false;
  bool ctrlDirty_ = true;
  bool menuDirty_ = false;
  bool panelBtnShown_ = false;
  int cameraMode_ = 0;  // 0 = original fixed wide angle, 1 = camera follow
  bool hudReady_ = false;
  bool hudAttempted_ = false;
  int hudW_ = 0;
  int hudH_ = 0;
  int ticks_ = 0;
  int sel_ = 5;
  bool follow_ = false;
  bool buoyMode_ = false;
  bool haveBuoy_ = false;
  double buoyX_ = 0.0, buoyY_ = 0.0, buoyZ_ = 0.0;
  bool cameraSet_ = false;

  // Telemetry subscription state.
  QString telemBase_;
  gazebo::transport::NodePtr node_;
  gazebo::transport::SubscriberPtr poseSub_;
  gazebo::transport::SubscriberPtr posSub_, velSub_, accSub_, attSub_, auxSub_;
  Sample cur_;
  bool hasPos_ = false, hasVel_ = false, hasAcc_ = false, hasAtt_ = false,
       hasAux_ = false;
  std::deque<Sample> hist_;
  bool dirty_ = true;
  double tFirst_ = 0.0, lastT_ = -1.0;
  double aSmoothZ_ = 0.0, aSmoothH_ = 0.0;
  double emergeT_ = -1.0;
  double roll0_ = 0.0, pitch0_ = 0.0, yaw0_ = 0.0, z0_ = 0.0;
  double zMax_ = -1e9, tZMax_ = 0.0;

  // Follower card state.
  bool hasFollowerPos_ = false;
  bool followLeft_ = false;
  double followSX_ = 0.0, followSY_ = 0.0;

  QElapsedTimer clock_;
  qint64 t0ms_ = 0;
  QPoint pressPos_;
  bool pressValid_ = false;
};

GZ_REGISTER_GUI_PLUGIN(SeaLaunchWaveHud)
}  // namespace gazebo
