// SeaLaunchSim GUI HUD plugin for Gazebo 11.
//
// HUD architecture: all panel graphics are pre-rendered PNGs (see
// GUI_Demo_Results/scripts/make_hud_assets.py) displayed as Ogre 2D overlays
// inside the 3D viewport, and the live vehicle coordinates are a Gazebo-native
// 3D MovableText.  No native Qt child windows are created over the GL viewport:
// under WSLg/Mesa llvmpipe those child windows eventually turn into black or
// ghost rectangles, while Ogre overlays and MovableText stay stable because
// they are part of the same GL surface.
//
// Scene switching: keys 1..9 ask switch_scene.sh to restart Gazebo with the
// selected world/sky/lighting/water preset.  A restart guarantees a clean
// world state for every ocean / lake / Milky Way scene and keeps the runtime
// logic simple (the HUD is rebuilt from then-current env vars at launch).
#include <gazebo/gui/GuiPlugin.hh>
#include <gazebo/gui/GuiIface.hh>
#include <gazebo/gui/MainWindow.hh>
#include <gazebo/gui/RenderWidget.hh>
#include <gazebo/gui/GLWidget.hh>
#include <gazebo/rendering/UserCamera.hh>
#include <gazebo/rendering/Camera.hh>
#include <gazebo/rendering/Scene.hh>
#include <gazebo/rendering/MovableText.hh>
#include <gazebo/rendering/Light.hh>
#include <gazebo/transport/Node.hh>
#include <gazebo/transport/Subscriber.hh>
#include <gazebo/transport/Publisher.hh>
#include <gazebo/msgs/poses_stamped.pb.h>
#include <gazebo/msgs/sky.pb.h>
#include <gazebo/msgs/scene.pb.h>

#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QEvent>
#include <QFileInfo>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QProcess>
#include <QString>
#include <QTimer>
#include <ignition/math/Color.hh>

#include <OgreRoot.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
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

#include <cmath>
#include <mutex>

namespace gazebo
{
namespace
{
struct Theme
{
  const char *key;
  const char *label;
  double hours;
  double ar;
  double ag;
  double ab;
};

const Theme kThemes[] = {
  {"clear", "晴空", 11.0, 0.56, 0.60, 0.66},
  {"dawn",  "晨曦",  6.33, 0.54, 0.42, 0.34},
  {"dusk",  "黄昏", 19.0, 0.48, 0.36, 0.29},
  {"night", "星夜", 22.0, 0.13, 0.16, 0.25},
  {"milky", "银河", 22.0, 0.025, 0.032, 0.055},
};
const int kThemeCount = 5;

// A scene is a complete "world + sky theme + display name" preset. Switching a
// scene restarts the Gazebo world through switch_scene.sh.
struct ScenePreset
{
  const char *id;
  const char *group;
  const char *label;
  const char *world;
  const char *theme;
  const char *name;
  const char *water;  // "lake" or "ocean"
};

const ScenePreset kScenes[] = {
  {"lake_clear",   "湖面", "晴空", "sealaunch_lake_view",        "clear", "湖面跨介质起飞",     "lake"},
  {"lake_dawn",    "湖面", "晨曦", "sealaunch_lake_view",        "dawn",  "湖面晨曦跨介质起飞", "lake"},
  {"lake_dusk",    "湖面", "黄昏", "sealaunch_lake_view",        "dusk",  "湖面黄昏跨介质起飞", "lake"},
  {"lake_night",   "湖面", "星夜", "sealaunch_lake_view",        "night", "湖面星夜跨介质起飞", "lake"},
  {"ocean_dawn",   "海洋", "晨曦", "sealaunch_ocean_view",       "dawn",  "海洋晨曦跨介质起飞", "ocean"},
  {"ocean_sunny",  "海洋", "晴天", "sealaunch_ocean_view",       "clear", "海洋晴天跨介质起飞", "ocean"},
  {"ocean_dusk",   "海洋", "黄昏", "sealaunch_ocean_view",       "dusk",  "海洋黄昏跨介质起飞", "ocean"},
  {"ocean_starry", "海洋", "星夜", "sealaunch_ocean_view",       "night", "海洋星夜跨介质起飞", "ocean"},
  {"ocean_milky",  "海洋", "银河", "sealaunch_ocean_milky_view", "milky", "海洋银河跨介质起飞", "ocean"},
};
const int kSceneCount = 9;

const char *kStatusTex[5] = {
  "status_wait.png", "status_surface.png", "status_exit.png",
  "status_climb.png", "status_hover.png"};
const char *kStatusName[5] = {
  "等待位姿", "水面待机", "跨介质出水", "空中爬升", "空中悬停"};

const char *kGroup = "SeaLaunchHUD";
const int kBrandW = 436, kBrandH = 105;
const int kSceneW = 833, kSceneH = 34;
const int kStatusW = 340, kStatusH = 98;
const int kHintW = 480, kHintH = 30;

QString Fmt(double v)
{
  if (std::fabs(v) < 0.005)
    v = 0.0;
  return QString::number(v, 'f', 2);
}
}  // namespace

class SeaLaunchHud : public GUIPlugin
{
public:
  SeaLaunchHud() : GUIPlugin() {}
  ~SeaLaunchHud() override
  {
    if (qApp)
      qApp->removeEventFilter(this);
    if (overlay_)
      overlay_->hide();
    if (node_)
      node_->Fini();
  }

  void Load(sdf::ElementPtr) override
  {
    auto mw = gazebo::gui::get_main_window();
    auto rw = mw ? mw->RenderWidget() : nullptr;
    auto gl = rw ? rw->findChild<gazebo::gui::GLWidget*>() : nullptr;
    gl_ = gl;
    mw_ = mw;
    if (!gl_)
    {
      qWarning() << "SeaLaunch HUD: GLWidget not found, HUD disabled.";
      return;
    }

    world_ = QString::fromStdString(gazebo::gui::get_world());
    if (world_.isEmpty())
      world_ = QStringLiteral("sealaunch_lake");
    // Scene selection: SEALAUNCH_SCENE_ID wins; otherwise infer from the
    // legacy SEALAUNCH_THEME / world pair so old launch scripts keep working.
    const QString sid = qEnvironmentVariable("SEALAUNCH_SCENE_ID");
    int found = -1;
    for (int i = 0; i < kSceneCount; ++i)
    {
      if (sid == QLatin1String(kScenes[i].id))
      {
        found = i;
        break;
      }
    }
    QString key = qEnvironmentVariable("SEALAUNCH_THEME");
    if (key.isEmpty())
      key = QStringLiteral("clear");
    if (found < 0)
    {
      int ti = 0;  // clear
      for (int i = 0; i < kThemeCount; ++i)
      {
        if (key == QLatin1String(kThemes[i].key))
        {
          ti = i;
          break;
        }
      }
      if (world_.contains("milky") || key == QLatin1String("milky"))
        found = 8;
      else if (world_.contains("ocean"))
      {
        const int mapOcean[] = {5, 4, 6, 7};  // clear, dawn, dusk, night
        found = mapOcean[ti % 4];
      }
      else
      {
        const int mapLake[] = {0, 1, 2, 3};  // clear, dawn, dusk, night
        found = mapLake[ti % 4];
      }
    }
    sceneIdx_ = found;
    theme_ = 0;
    for (int i = 0; i < kThemeCount; ++i)
    {
      if (QString::fromLatin1(kScenes[sceneIdx_].theme) == QLatin1String(kThemes[i].key))
      {
        theme_ = i;
        break;
      }
    }
    const QString scene = qEnvironmentVariable("SEALAUNCH_SCENE_NAME");
    sceneName_ = scene.isEmpty() ? QString::fromUtf8(kScenes[sceneIdx_].name) : scene;

    // Keep the GUIPlugin container hidden; the HUD is rendered by Ogre.
    this->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    this->setAttribute(Qt::WA_NoSystemBackground, true);
    this->setAutoFillBackground(false);
    this->setGeometry(0, 0, 0, 0);
    this->hide();

    if (mw_)
      mw_->SetLeftPaneVisibility(false);

    if (qApp)
      qApp->installEventFilter(this);
    SetupTransport();
    TryBuildHud();

    QTimer *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this]() { this->Tick(); });
    timer->start(33);

    QTimer::singleShot(120, this, [this]() { this->ApplyPreset(sceneIdx_); });
  }

protected:
  bool eventFilter(QObject *obj, QEvent *ev) override
  {
    if (ev->type() == QEvent::KeyPress)
    {
      auto *ke = static_cast<QKeyEvent *>(ev);
      if (!(ke->modifiers() & (Qt::ControlModifier | Qt::AltModifier |
                               Qt::MetaModifier)))
      {
        const int k = ke->key();
        if (k >= Qt::Key_1 && k < Qt::Key_1 + kSceneCount)
        {
          RequestScene(k - Qt::Key_1);
          return true;
        }
      }
    }
    // Click on one of the scene pills: the pills are drawn by the Ogre overlay,
    // so translate the GLWidget click position into a scene index.
    if (ev->type() == QEvent::MouseButtonPress)
    {
      auto *me = static_cast<QMouseEvent *>(ev);
      if (me->button() == Qt::LeftButton)
      {
        pressPos_ = me->globalPos();
        pressValid_ = true;
      }
    }
    else if (ev->type() == QEvent::MouseButtonRelease && pressValid_)
    {
      auto *me = static_cast<QMouseEvent *>(ev);
      pressValid_ = false;
      if (me->button() == Qt::LeftButton && gl_ &&
          (me->globalPos() - pressPos_).manhattanLength() < 8)
      {
        const QPoint p = gl_->mapFromGlobal(me->globalPos());
        const int x0 = gl_->width() - 12 - kSceneW;
        if (p.x() >= x0 + 83 && p.x() < x0 + kSceneW && p.y() >= 10 &&
            p.y() <= 10 + kSceneH)
        {
          const int idx = (p.x() - x0 - 83) / 84;
          if (idx >= 0 && idx < kSceneCount)
          {
            RequestScene(idx);
            return true;
          }
        }
      }
    }
    return QWidget::eventFilter(obj, ev);
  }

  // ---- transport --------------------------------------------------------
  void SetupTransport()
  {
    node_.reset(new transport::Node());
    node_->Init();
    const std::string prefix = "/gazebo/" + world_.toStdString() + "/";
    poseSub_ = node_->Subscribe(prefix + "pose/info", &SeaLaunchHud::OnPose,
                                this);
    skyPub_ = node_->Advertise<msgs::Sky>(prefix + "sky");
    scenePub_ = node_->Advertise<msgs::Scene>(prefix + "scene");
  }

  void OnPose(ConstPosesStampedPtr &_msg)
  {
    for (int i = 0; i < _msg->pose_size(); ++i)
    {
      const auto &p = _msg->pose(i);
      if (p.name() == "sealaunch_mini")
      {
        std::lock_guard<std::mutex> lock(mtx_);
        px_ = p.position().x();
        py_ = p.position().y();
        pz_ = p.position().z();
        havePose_ = true;
        return;
      }
    }
  }

  void PublishSky()
  {
    if (!skyPub_)
      return;
    msgs::Sky sky;
    sky.set_time(kThemes[theme_].hours);
    skyPub_->Publish(sky);
  }

  void PublishScene()
  {
    if (!scenePub_)
      return;
    const Theme &t = kThemes[theme_];
    msgs::Scene scene;
    scene.set_name("default");
    auto *amb = scene.mutable_ambient();
    amb->set_r(static_cast<float>(t.ar));
    amb->set_g(static_cast<float>(t.ag));
    amb->set_b(static_cast<float>(t.ab));
    amb->set_a(1.0f);
    scenePub_->Publish(scene);
  }

  // Ask the helper script to stop this simulation and launch the selected
  // scene in a fresh Gazebo process.
  void RequestScene(int idx)
  {
    if (idx < 0 || idx >= kSceneCount || idx == sceneIdx_)
      return;
    QString script = qEnvironmentVariable("SEALAUNCH_SWITCH_SCRIPT");
    if (script.isEmpty())
    {
      QString ws = qEnvironmentVariable("SEALAUNCH_WS");
      if (ws.isEmpty())
        ws = QStringLiteral("/root/sealaunch_ws");
      script = ws + "/GUI_Demo_Results/scripts/switch_scene.sh";
    }
    qWarning() << "SeaLaunch HUD: switch scene ->" << kScenes[idx].id
               << "via" << script;
    const bool ok = QProcess::startDetached(
        QStringLiteral("/bin/bash"),
        QStringList() << script << QString::fromLatin1(kScenes[idx].id));
    if (!ok)
      qWarning() << "SeaLaunch HUD: failed to launch" << script;
  }

  // Apply theme-dependent scene properties: ambient, fog, SkyX mode, the four
  // directional lights and the Gerstner water material. Called several times
  // after launch because the rendering scene, lights and wave material become
  // available at different moments during startup.
  void ApplyEnvironment()
  {
    auto cam = gazebo::gui::get_active_camera();
    if (!cam)
      return;
    auto scene = cam->GetScene();
    if (!scene)
      return;
    const Theme &t = kThemes[theme_];
    scene->SetAmbientColor(
        ignition::math::Color(static_cast<float>(t.ar),
                              static_cast<float>(t.ag),
                              static_cast<float>(t.ab), 1.0f));

    float fr = 0.56f, fg = 0.68f, fb = 0.80f, fa = 0.35f;
    const bool ocean = QString::fromLatin1(kScenes[sceneIdx_].water) ==
                       QLatin1String("ocean");
    if (theme_ == 1)       // dawn
    {
      fr = 0.72f; fg = 0.52f; fb = 0.38f; fa = 0.42f;
    }
    else if (theme_ == 2)  // dusk
    {
      fr = 0.58f; fg = 0.38f; fb = 0.30f; fa = 0.42f;
    }
    else if (theme_ == 3)  // night
    {
      fr = 0.05f; fg = 0.07f; fb = 0.12f; fa = 0.48f;
    }
    else if (theme_ == 4)  // milky way
    {
      fr = 0.015f; fg = 0.020f; fb = 0.040f; fa = 0.55f;
    }
    scene->SetFog("linear", ignition::math::Color(fr, fg, fb, fa),
                  ocean ? 0.012 : 0.015, 25.0, ocean ? 260.0 : 220.0);

    // SkyX supplies procedural sky/clouds/sun for every scene except the
    // Milky Way world, which paints its own ESO panorama dome.
    scene->SetSkyXMode(theme_ == 4 ? rendering::Scene::GZ_SKYX_NONE
                                   : rendering::Scene::GZ_SKYX_ALL);

    auto setLight = [](rendering::Scene *s, const char *name,
                       float r, float g, float b,
                       float sr, float sg, float sb,
                       double dx, double dy, double dz) {
      auto light = s->GetLight(name);
      if (!light)
        return;
      light->SetDiffuseColor(ignition::math::Color(r, g, b, 1.0f));
      light->SetSpecularColor(ignition::math::Color(sr, sg, sb, 1.0f));
      light->SetDirection(ignition::math::Vector3d(dx, dy, dz));
    };

    if (theme_ == 0)  // clear
    {
      setLight(scene.get(), "sun", 1.00f, 0.97f, 0.90f, 1.0f, 0.98f, 0.92f,
               -0.52, -0.55, -0.65);
      setLight(scene.get(), "sun_diffuse_1", 0.70f, 0.85f, 0.78f, 0.80f, 1.0f, 0.85f,
               -0.90, -0.40, -0.70);
      setLight(scene.get(), "sun_diffuse_2", 0.55f, 0.70f, 0.62f, 0.30f, 0.50f, 0.35f,
               -0.30, -0.30, -0.90);
      setLight(scene.get(), "sun_diffuse_3", 0.60f, 0.75f, 0.67f, 0.40f, 0.60f, 0.45f,
               0.50, 0.50, -0.70);
    }
    else if (theme_ == 1)  // dawn
    {
      setLight(scene.get(), "sun", 1.00f, 0.62f, 0.38f, 1.0f, 0.72f, 0.52f,
               -0.80, -0.50, -0.30);
      setLight(scene.get(), "sun_diffuse_1", 0.58f, 0.38f, 0.26f, 0.65f, 0.42f, 0.28f,
               -0.90, -0.35, -0.25);
      setLight(scene.get(), "sun_diffuse_2", 0.40f, 0.30f, 0.25f, 0.35f, 0.28f, 0.24f,
               -0.25, -0.75, -0.55);
      setLight(scene.get(), "sun_diffuse_3", 0.50f, 0.37f, 0.28f, 0.45f, 0.35f, 0.27f,
               0.60, 0.35, -0.55);
    }
    else if (theme_ == 2)  // dusk
    {
      setLight(scene.get(), "sun", 1.00f, 0.56f, 0.30f, 1.0f, 0.66f, 0.42f,
               0.80, 0.50, -0.30);
      setLight(scene.get(), "sun_diffuse_1", 0.62f, 0.38f, 0.24f, 0.70f, 0.42f, 0.26f,
               0.90, 0.35, -0.25);
      setLight(scene.get(), "sun_diffuse_2", 0.44f, 0.30f, 0.22f, 0.36f, 0.28f, 0.22f,
               0.25, 0.75, -0.55);
      setLight(scene.get(), "sun_diffuse_3", 0.54f, 0.40f, 0.26f, 0.45f, 0.35f, 0.26f,
               -0.60, -0.35, -0.55);
    }
    else if (theme_ == 3)  // night (moonlit)
    {
      setLight(scene.get(), "sun", 0.34f, 0.42f, 0.64f, 0.42f, 0.52f, 0.82f,
               -0.35, -0.30, -0.85);
      setLight(scene.get(), "sun_diffuse_1", 0.20f, 0.25f, 0.38f, 0.22f, 0.28f, 0.42f,
               -0.60, -0.35, -0.70);
      setLight(scene.get(), "sun_diffuse_2", 0.14f, 0.18f, 0.27f, 0.12f, 0.16f, 0.24f,
               -0.20, -0.60, -0.75);
      setLight(scene.get(), "sun_diffuse_3", 0.18f, 0.23f, 0.35f, 0.18f, 0.22f, 0.32f,
               0.45, 0.35, -0.80);
    }
    else  // milky way: starry ambient only, no strong key light
    {
      setLight(scene.get(), "sun", 0.26f, 0.32f, 0.48f, 0.30f, 0.36f, 0.52f,
               -0.35, -0.30, -0.85);
      setLight(scene.get(), "sun_diffuse_1", 0.16f, 0.20f, 0.30f, 0.16f, 0.20f, 0.30f,
               -0.50, -0.40, -0.75);
      setLight(scene.get(), "sun_diffuse_2", 0.10f, 0.13f, 0.20f, 0.08f, 0.10f, 0.16f,
               -0.15, -0.60, -0.78);
      setLight(scene.get(), "sun_diffuse_3", 0.14f, 0.18f, 0.27f, 0.12f, 0.15f, 0.22f,
               0.40, 0.35, -0.82);
    }
  }

  // Tune the UUV Gerstner wave shader (deep/shallow colour, fresnel, cubemap
  // reflection gain) so the same ocean mesh reads as daylight, golden hour,
  // moonlit night or a dark Milky Way sea.
  void TuneWater()
  {
    struct Water
    {
      float dr, dg, db;
      float sr, sg, sb;
      float fresnel;
      float hdr;
    };
    const Water table[5] = {
        {0.00f, 0.07f, 0.20f, 0.00f, 0.48f, 0.68f, 5.0f, 0.40f},  // clear
        {0.05f, 0.04f, 0.06f, 0.34f, 0.20f, 0.12f, 4.5f, 0.30f},  // dawn
        {0.05f, 0.035f, 0.045f, 0.32f, 0.18f, 0.10f, 4.5f, 0.24f}, // dusk
        {0.010f, 0.015f, 0.035f, 0.030f, 0.060f, 0.120f, 4.5f, 0.07f}, // night
        {0.004f, 0.006f, 0.018f, 0.015f, 0.035f, 0.080f, 4.5f, 0.028f}, // milky
    };
    const Water &w = table[theme_];
    try
    {
      Ogre::MaterialPtr mat;
      const auto &groups =
          Ogre::ResourceGroupManager::getSingleton().getResourceGroups();
      for (const auto &g : groups)
      {
        mat = Ogre::MaterialManager::getSingleton().getByName(
            "ASVWaveSim/GerstnerWaves", g);
        if (!mat.isNull())
          break;
      }
      if (mat.isNull())
        return;
      auto *pass = mat->getTechnique(0)->getPass(0);
      auto params = pass->getFragmentProgramParameters();
      if (params.isNull())
        return;
      params->setNamedConstant("deepColor",
                               Ogre::Vector4(w.dr, w.dg, w.db, 1.0f));
      params->setNamedConstant("shallowColor",
                               Ogre::Vector4(w.sr, w.sg, w.sb, 1.0f));
      params->setNamedConstant("fresnelPower", w.fresnel);
      params->setNamedConstant("hdrMultiplier", w.hdr);
    }
    catch (const Ogre::Exception &e)
    {
      qWarning() << "SeaLaunch HUD: water material not ready:"
                 << QString::fromStdString(e.getDescription());
    }
  }

  void ApplyPreset(int idx)
  {
    if (idx < 0 || idx >= kSceneCount)
      return;
    sceneIdx_ = idx;
    theme_ = 0;
    for (int i = 0; i < kThemeCount; ++i)
    {
      if (QString::fromLatin1(kScenes[idx].theme) == QLatin1String(kThemes[i].key))
      {
        theme_ = i;
        break;
      }
    }
    SetSceneMaterial(sceneIdx_);
    PublishSky();
    PublishScene();
    ApplyEnvironment();
    TuneWater();
    const int delays[] = {250, 600, 1100, 1800, 2800};
    for (int d : delays)
    {
      QTimer::singleShot(d, this, [this]() {
        this->PublishSky();
        this->PublishScene();
        this->ApplyEnvironment();
        this->TuneWater();
      });
    }
    qWarning() << "SeaLaunch HUD: scene =" << kScenes[idx].id
               << "theme =" << kThemes[theme_].key
               << "hours =" << kThemes[theme_].hours;
  }

  // ---- Ogre overlay HUD ---------------------------------------------------
  QString HudDir() const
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

  void CreateHudMaterial(const QString &matName, const QString &texName)
  {
    Ogre::TextureManager::getSingleton().load(texName.toStdString(),
                                             kGroup);
    // OverlayElement::setMaterialName() resolves names through the default
    // material group, so the HUD materials must live there (the textures
    // themselves stay in the SeaLaunchHUD resource group).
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

    const QString dir = HudDir();
    if (!QDir(dir).exists())
    {
      qWarning() << "SeaLaunch HUD: media dir not found:" << dir;
      return;
    }
    QStringList required;
    required << "brand.png" << "hint.png";
    for (int i = 0; i < kSceneCount; ++i)
      required << QStringLiteral("scene_%1.png").arg(i);
    for (int i = 0; i < 5; ++i)
      required << QString::fromLatin1(kStatusTex[i]);
    for (const QString &f : required)
    {
      if (!QFileInfo(dir + "/" + f).exists())
      {
        qWarning() << "SeaLaunch HUD: missing HUD asset" << f;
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
          "SeaLaunchHUDOverlay");
      overlay_->setZOrder(650);

      CreateHudMaterial(QStringLiteral("SeaLaunchHUD/Brand"), "brand.png");
      CreateHudMaterial(QStringLiteral("SeaLaunchHUD/Hint"), "hint.png");
      for (int i = 0; i < kSceneCount; ++i)
      {
        CreateHudMaterial(QStringLiteral("SeaLaunchHUD/Scene%1").arg(i),
                          QStringLiteral("scene_%1.png").arg(i));
      }
      for (int i = 0; i < 5; ++i)
      {
        CreateHudMaterial(QStringLiteral("SeaLaunchHUD/Status%1").arg(i),
                          QString::fromLatin1(kStatusTex[i]));
      }

      brandPanel_ = CreatePanel("SLHUD_Brand", "SeaLaunchHUD/Brand",
                                kBrandW, kBrandH);
      scenePanel_ = CreatePanel("SLHUD_Scenes", "SeaLaunchHUD/Scene0",
                                kSceneW, kSceneH);
      statusPanel_ = CreatePanel("SLHUD_Status", "SeaLaunchHUD/Status0",
                                 kStatusW, kStatusH);
      hintPanel_ = CreatePanel("SLHUD_Hint", "SeaLaunchHUD/Hint",
                               kHintW, kHintH);
      overlay_->show();
      hudReady_ = true;
      SetSceneMaterial(sceneIdx_);
      SetStatusMaterial(0);
      ApplyOverlayLayout();
      auto cam = gazebo::gui::get_active_camera();
      bool vpOverlay = false;
      if (cam && cam->OgreViewport())
      {
        cam->OgreViewport()->setOverlaysEnabled(true);
        vpOverlay = cam->OgreViewport()->getOverlaysEnabled();
      }
      qWarning() << "SeaLaunch HUD: Ogre overlay ready, visible ="
                 << overlay_->isVisible() << "viewportOverlays =" << vpOverlay
                 << "media =" << dir;
    }
    catch (const Ogre::Exception &e)
    {
      qWarning() << "SeaLaunch HUD: overlay init failed:"
                 << QString::fromStdString(e.getDescription());
    }
  }

  void ApplyOverlayLayout()
  {
    if (!hudReady_ || !gl_ || !brandPanel_ || !scenePanel_ || !statusPanel_ ||
        !hintPanel_)
      return;
    const int W = gl_->width();
    const int H = gl_->height();
    if (W <= 0 || H <= 0)
      return;
    hudW_ = W;
    hudH_ = H;
    brandPanel_->setPosition(12, 22);
    scenePanel_->setPosition(W - 12 - kSceneW, 10);
    statusPanel_->setPosition(12, H - 12 - kStatusH);
    hintPanel_->setPosition(W - 12 - kHintW, H - 12 - kHintH);
  }

  void SetSceneMaterial(int idx)
  {
    sceneShown_ = idx;
    if (scenePanel_ && idx >= 0 && idx < kSceneCount)
      scenePanel_->setMaterialName(
          QStringLiteral("SeaLaunchHUD/Scene%1").arg(idx).toStdString());
  }

  void SetStatusMaterial(int idx)
  {
    if (idx < 0 || idx > 4)
      idx = 0;
    if (statusShown_ == idx)
      return;
    statusShown_ = idx;
    if (statusPanel_)
      statusPanel_->setMaterialName(
          QStringLiteral("SeaLaunchHUD/Status%1").arg(idx).toStdString());
  }

  static int PhaseIdx(bool have, double z)
  {
    if (!have)
      return 0;
    if (z < -0.03)
      return 1;
    if (z < 0.20)
      return 2;
    if (z < 1.75)
      return 3;
    return 4;
  }

  // ---- 3D coordinate annotation (MovableText) ---------------------------
  void UpdateMarker(bool have, double x, double y, double z)
  {
    if (!have)
      return;
    auto cam = gazebo::gui::get_active_camera();
    if (!cam)
      return;
    auto scene = cam->GetScene();
    if (!scene)
      return;
    Ogre::SceneManager *mgr = scene->OgreSceneManager();
    if (!mgr)
      return;

    const QString txt = QStringLiteral("x = %1 m   y = %2 m   z = %3 m")
                            .arg(Fmt(x), Fmt(y), Fmt(z));
    if (!markerNode_ || !markerText_)
    {
      markerNode_ = mgr->getRootSceneNode()->createChildSceneNode(
          "sealaunch_coord_node");
      auto *mt = new rendering::MovableText();
      mt->Load("sealaunch_coord_text", txt.toStdString(), "Arial", 0.062f,
               ignition::math::Color(1.0f, 0.88f, 0.25f, 1.0f));
      mt->SetTextAlignment(rendering::MovableText::H_CENTER,
                           rendering::MovableText::V_ABOVE);
      markerNode_->attachObject(mt);
      markerText_ = mt;
    }
    if (markerText_->Text() != txt.toStdString())
      markerText_->SetText(txt.toStdString());
    markerNode_->setPosition(Ogre::Vector3(x, y, z + 0.30));
  }

  // ---- per-frame update --------------------------------------------------
  void Tick()
  {
    if (this->isVisible())
    {
      this->setGeometry(0, 0, 0, 0);
      this->hide();
    }
    auto mw = gazebo::gui::get_main_window();
    auto rw = mw ? mw->RenderWidget() : nullptr;
    auto gl = rw ? rw->findChild<gazebo::gui::GLWidget*>() : nullptr;
    if (!gl)
      return;
    gl_ = gl;
    mw_ = mw;
    const int W = gl->width();
    const int H = gl->height();
    if (W <= 0 || H <= 0)
      return;

    ++ticks_;
    if (ticks_ == 10 || ticks_ == 30 || ticks_ == 52)
    {
      if (mw_)
        mw_->SetLeftPaneVisibility(false);
    }
    if (!hudReady_)
      TryBuildHud();
    if (hudReady_ && (W != hudW_ || H != hudH_))
      ApplyOverlayLayout();
    if (hudReady_ && overlay_)
      overlay_->show();
    if (ticks_ == 20 || ticks_ == 45 || ticks_ == 80 || ticks_ == 150)
    {
      ApplyEnvironment();
      TuneWater();
    }

    bool have = false;
    double x0 = 0.0, y0 = 0.0, z0 = 0.0;
    {
      std::lock_guard<std::mutex> lock(mtx_);
      have = havePose_;
      x0 = px_;
      y0 = py_;
      z0 = pz_;
    }
    UpdateMarker(have, x0, y0, z0);
    SetStatusMaterial(PhaseIdx(have, z0));
  }

private:
  gazebo::gui::GLWidget *gl_ = nullptr;
  gazebo::gui::MainWindow *mw_ = nullptr;

  Ogre::Overlay *overlay_ = nullptr;
  Ogre::PanelOverlayElement *brandPanel_ = nullptr;
  Ogre::PanelOverlayElement *scenePanel_ = nullptr;
  Ogre::PanelOverlayElement *statusPanel_ = nullptr;
  Ogre::PanelOverlayElement *hintPanel_ = nullptr;
  bool hudReady_ = false;
  bool hudAttempted_ = false;
  int hudW_ = 0;
  int hudH_ = 0;
  int ticks_ = 0;
  int sceneShown_ = -1;
  int statusShown_ = -1;

  QString world_;
  QString sceneName_;
  int sceneIdx_ = 0;
  int theme_ = 0;

  Ogre::SceneNode *markerNode_ = nullptr;
  rendering::MovableText *markerText_ = nullptr;
  QPoint pressPos_;
  bool pressValid_ = false;

  transport::NodePtr node_;
  transport::SubscriberPtr poseSub_;
  transport::PublisherPtr skyPub_;
  transport::PublisherPtr scenePub_;

  std::mutex mtx_;
  bool havePose_ = false;
  double px_ = 0.0;
  double py_ = 0.0;
  double pz_ = 0.0;
};

GZ_REGISTER_GUI_PLUGIN(SeaLaunchHud)
}  // namespace gazebo
