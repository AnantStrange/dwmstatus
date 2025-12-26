# DWMSTATUS - A Threaded Application to set your dwm-status

## License
GNU GPL v3

## FAQ

<details>
<summary>Expand</summary>

### Why does it exist ?

> - This project exist as a part of me learning cpp by building projects.
> - I use dwm along dwmblocks and am just trying to learn cpp by rebuilding suckless softwares i use.

### Difference to DwmBlocks ?
> - Dwmblocks runs all script in a simple loop, waiting for output from each script before moving to other script.<br>
> - For most scripts going in a statusbar will take short execution time and this wont be problem, but still that leaves the code to be easily broken by a script that takes significant time, or a script that fails.<br>
> - Dwmblocks does not handle all those cases, but dwmstatus does. The how is explained outisde this FAQ.

</details>

## Features

- All scripts are run in their own thread. So no time is wasted waiting for slower threads.
- Partial updates to statusbar, as each script returns their output.
- Only updates if statusbar has changed.

> [!IMPORTANT]
> Currently cannot update script by "clinking the bar" like dwmstatus allows.
> That is work in progress and will be updated soon hopefully.


## Configs
The source code is the documentation! 

> [dwmstatus.hpp](dwmstatus.hpp)
```cpp
constexpr std::string DELIM = " | ";
constexpr bool STRIP_TRAIL_WSPACE = false;

constexpr bool ERROR_NOTIFY = false;
constexpr bool ERROR_RETAIN_OUTPUT = false;

constexpr std::chrono::seconds TIMEOUT = 10s;
constexpr bool TIMEOUT_NOTIFY = false;
constexpr bool TIMEOUT_RETAIN_OUTPUT = false;
```

- ERROR_NOTIFY : If your script fails, a dunst notification will be sent.
- ERROR_RETAIN_OUTPUT : if your script fails, dont update the prev status, or update with "Ret : ${return_code}"

- TIMEOUT : If your script takes more than TIMEOUT, kill it. Unit = s, no floating numbers in seconds.
- TIMEOUT_NOTIFY : If your script time outs, a dunst notification will be sent.
- TIMEOUT_RETAIN_OUTPUT : If your script fails, dont update the prev status, or update with "Timout : ${script}"

> [dwmstatus.cpp](dwmstatus.cpp)<br>
> in `int main()`
``` cpp
    static constexpr Script scripts[] = {
        // cmd, interval, signal
        {"cpu.sh",		5s,	15},
        {"nettraf.sh",	2s,	17},  
        {"disks.sh",  	300s,    18},
        {"memory.sh",	10s,	19},
        {"load.sh",		120s,	20},
        {"volume.sh",	30s,	21},
        {"battery.sh",	90s,	22},
        {"clock.sh",     120s, 23},
        {"wifistatus.sh",60s, 24},
    };
```

- For units of interval same as explained in TIMEOUT point.

The installation also installs the man page for reading with same information - <br>
`man dwmstatus`/`dwmstatus.1`


## ScreenShots
<details>
<summary>Expand</summary>

![Screenshot_1.jpg](./screenshots/Screenshot_1.jpg "DWM Status Screenshot")

</details>


## Build & Installation for newbs

```bash
git clone https://github.com/AnantStrange/dwmstatus.git
cd dwmstatus
cmake -S . -B build
cmake --build build
./build/dwmstatus

# Installation to /usr/local/bin
sudo cmake --install build
# uninstall manually
sudo rm /usr/local/bin/dwmstatus
```

## Dependencies
- Dunst (If notifications wanted) 

## TODOs
- Write a patch to dwm for using socket to communicate instead of signals.
  - Finally use that socket to introduce "clickable" reactivity like dwmblocks

