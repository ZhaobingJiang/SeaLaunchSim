# Tutorial 2 — Worlds & robots

**Goal:** understand how a launch file chooses a robot and a world, so you can
mix and match them yourself.

---

## 1. The anatomy of a launch file

Open `sealaunch_gazebo/launch/sealaunch_f.launch` in an editor. Near the top you'll see
arguments with defaults — these are the knobs you can override from the command
line:

```xml
<arg name="mav_name"   default="sealaunch_f"/>     <!-- which robot -->
<arg name="world_name" default="sealaunch_lake"/>  <!-- which world -->
<arg name="paused"     default="true"/>        <!-- start paused? -->
<arg name="gui"        default="true"/>         <!-- show the Gazebo window? -->
```

Further down, the world is loaded …

```xml
<arg name="world_name" value="$(find sealaunch_gazebo)/worlds/$(arg world_name).world"/>
```

… and the robot is spawned from its model file:

```xml
<include file="$(find sealaunch_gazebo)/launch/spawn_mav.launch">
  <arg name="model" value="$(find sealaunch_description)/$(arg mav_name)/config/mav_generic_odometry_sensor.gazebo"/>
</include>
```

So `mav_name` picks both the ROS namespace **and** the model directory under
`sealaunch_description/`, while `world_name` picks a `.world` file from
`sealaunch_gazebo/worlds/`. A model also needs matching controller YAML files, so
`mav_name` is not an arbitrary model switch; use the supplied launch file for
each robot family.

## 2. Override an argument from the command line

Any `<arg>` can be set as `name:=value`. For example, launch the same quad in an
empty world, running immediately (not paused), without the GUI:

```bash
roslaunch sealaunch_gazebo sealaunch_f.launch world_name:=sealaunch_empty paused:=false gui:=false
```

This is the single most useful skill in ROS launching — you rarely need to edit a
launch file just to change the world or start state.

## 3. The robot catalogue

Each robot is a directory under `sealaunch_description/`. Use these supported launch
entries rather than passing every model through `sealaunch_f.launch`:

| Robot | Domain | Launch file |
|-------|--------|-------------|
| `sealaunch_f` | Air ⇄ water | `sealaunch_f.launch` |
| `sealaunch_mini` | Air ⇄ water | `sealaunch_mini_lake.launch` |
| `sealaunch_husky` | Land + air + underwater components | `sealaunch_husky_UGV_UAV_UUV.launch` |
| `rexrov_spotlight` | Underwater | `sealaunch_rexrov_sim.launch` or `rexrov_lake.launch` |

There are also dedicated **hardware-in-the-loop** clones (`sealaunch_f_mav`,
`sealaunch_mini_hil`, `sealaunch_husky_hil`) — covered in Tutorial 7 — and experimental
or test models (`sealaunch_beetle`, `sealaunch_rocket`, and the gantry rigs). See
[`sealaunch_description/README.md`](../../sealaunch_description/README.md) for the model
file convention (`<robot>_base.xacro` + `UAV/`, `UUV/`, `UGV/` sub-macros).

## 4. The world catalogue

List everything your build ships:

```bash
ls $(rospack find sealaunch_gazebo)/worlds
```

The ones you'll use most:

| `world_name` | What's in it |
|--------------|--------------|
| `sealaunch_empty`            | Bare ground plane — fast, good for first tests. |
| `sealaunch_lake`             | Lake with a spectral wave field + lake bottom (default for the transmedium demos). |
| `sealaunch_ocean`            | Open ocean with waves. |
| `sealaunch_empty_underwater` | Submerged box for underwater dynamics. |
| `sealaunch_hitl` / `sealaunch_hitl_ocean` | Lightweight real-time worlds for hardware-in-the-loop (Tutorial 7). |

## 5. Try it

Spawn the transmedium mini in the ocean instead of the lake:

```bash
roslaunch sealaunch_gazebo sealaunch_mini_lake.launch world_name:=sealaunch_ocean
```

> **Tip:** not every robot/world pairing is meaningful (don't put an aerial-only
> quad underwater and expect it to swim). When in doubt, use the purpose-built
> launch files (`sealaunch_mini_lake.launch`, `sealaunch_husky_UGV_UAV_UUV.launch`, …) —
> they pair a robot with a sensible world and any helper nodes it needs.

---

**Next:** [Tutorial 3 — Transmedium take-off](03-transmedium-takeoff.md).
