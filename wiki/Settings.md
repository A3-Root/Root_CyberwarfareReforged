# Settings

Source order: RCW System module, mission header `m_ROOT_RCW_Settings`, `Configs/ROOT_RCW/Settings.conf`. Game Master: Power costs (keys ending in _cost) and Settings (other keys).

| Setting | Default | Key |
|---|---|---|
| Default tools directory | /network/tools | - |
| Link lists show every computer | on | - |
| Door / light / drone side / drone disable / custom / vehicle / GPS / power grid / Remote Access cost (Wh) | 2 / 1 / 20 / 10 / 10 / 2 / 10 / 15 / 5 | door_cost, light_cost, drone_side_cost, drone_hack_cost, custom_cost, vehicle_cost, gps_cost, powergrid_cost, hackssh_cost |
| Door start state | unchanged | door_start_state (0 unchanged, 1 open, 2 closed, 3 locked open, 4 locked closed, 5 unlocked) |
| Device identifiers | on | identifiers |
| Identifiers need a network | on | identifier_online |
| Identifier grant time (s) | 600 | grant_seconds |
| GPS sweep chance without / with tracker | 0.3 / 0.8 | gps_chance_normal, gps_chance_tool |
| GPS marker colour entry active / last ping | 1 / 3 | - |
| GPS plant faction whitelist | everyone | - |
| Remote Access enabled | on | hackssh_enabled |
| Remote Access idle timeout (s) | 600 | hackssh_idle |
| Cleanup enabled / interval (s) / strikes | on / 60 / 3 | cleanup |
| Rubber Ducky account / user / password | on / ducky / quack | - |
| Hackerman splash / cooldown (s) / video | on / 300 / none | intro |
