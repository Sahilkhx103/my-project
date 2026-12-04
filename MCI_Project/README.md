# STM32 Self-Balancing Robot

**Microcontrollers and Interfacing (MCI) — Final Project**

A two-wheeled self-balancing robot implemented on the STM32F3 Discovery board. The firmware estimates pitch using the onboard accelerometer and gyroscope, computes a corrective motor command using a PID controller operated in PD mode, and drives two DC motors through a TB6612FNG dual H-bridge motor driver. A hardware timer schedules the control loop at 200 Hz, while UART streams sensor and controller telemetry to a Python plotting application.

The project extends basic balancing with adaptive sensor fusion, direction-dependent motor compensation, startup validation, latched fault protection and real-time execution profiling.

## 1. Project status

| Item | Configuration / status |
| --- | --- |
| Firmware baseline | [`v1.0-balancing`](https://github.com/Sahilkhx103/my-project/tree/v1.0-balancing/MCI_Project), commit `b07660fe` |
| Submission branch | [`main`](https://github.com/Sahilkhx103/my-project/tree/main/MCI_Project); repository cleanup and plotting setup added in `a7ed8388` |
| Controller | STM32F303VCT6 (Arm Cortex-M4F), 48 MHz |
| Control and PWM frequencies | 200 Hz and 10 kHz, respectively |
| Motor supply during lab tuning | Regulated 8 V |
| Demonstrated functionality | Independent balancing and corrective movement in both directions |
| Remaining performance limitation | Consistent recovery from repeated disturbances has not yet been established |

## 2. Hardware

| Component | Function |
| --- | --- |
| STM32F3 Discovery | Sensor acquisition, control computation, PWM and communication |
| Onboard LSM303DLHC accelerometer | Gravity-based pitch estimate and acceleration magnitude |
| Onboard gyroscope (observed WHO_AM_I = `0xD3`, consistent with I3G4250D) | Angular velocity about the Y axis |
| Keyestudio KS0377 / TB6612FNG motor driver | Dual H-bridge for bidirectional motor actuation |
| Two DC geared motors and wheels | Move the wheel axle under the robot's centre of mass |
| Regulated DC motor supply | Motor power; use a voltage and current limit suitable for the hardware |
| ST-LINK / USB serial connection | Programming, debugging and UART telemetry when the VCP is routed correctly |

### Hardware architecture

```mermaid
flowchart LR
    A[Onboard accelerometer] -->|I2C1| MCU[STM32F303VCT6]
    G[Onboard gyroscope] -->|SPI1| MCU
    MCU -->|TIM4 PWM and GPIO| H[TB6612FNG motor driver]
    P[Motor supply] --> H
    H --> R[Right motor]
    H --> L[Left motor]
    R --> B[Robot motion]
    L --> B
    B -. Physical feedback .-> A
    B -. Physical feedback .-> G
    MCU -->|USART1 115200 baud| PC[PC live plotting]
```

### Pin assignments

The following table describes the firmware pin configuration. Verify physical motor-driver wiring, especially STBY, against the assembled robot before powering it.

| Peripheral / signal | STM32 pin | Connection / purpose |
| --- | --- | --- |
| I2C1 SCL | PB6 | Onboard accelerometer clock |
| I2C1 SDA | PB7 | Onboard accelerometer data |
| SPI1 SCK | PA5 | Onboard gyroscope clock |
| SPI1 MISO | PA6 | Gyroscope data to MCU |
| SPI1 MOSI | PA7 | MCU data to gyroscope |
| Gyroscope CS | PE3 | Active-low chip select |
| AIN1 / AIN2 | PC0 / PC1 | Right motor direction |
| BIN1 / BIN2 | PC2 / PC3 | Left motor direction |
| TIM4 CH1 / PWMA | PD12 | Right motor PWM |
| TIM4 CH2 / PWMB | PD13 | Left motor PWM |
| STBY | PD4 | Configured motor-driver standby signal; initialized high |
| USART1 TX / RX | PC4 / PC5 | Serial telemetry interface |
| Calibration LED | PE8 | On during the two-second calibration |
| Heartbeat LED | PE9 | Toggles every 100 control iterations (0.5 s) |
| SWDIO / SWCLK | PA13 / PA14 | ST-LINK programming and debugging |

The STM32 and motor driver require a common ground. Connect motor power and logic power according to the driver board specifications; do not power the motors from the MCU's logic supply. Use 3.3 V UART logic if an external serial adapter is required.

## 3. Software structure

```text
MCI_Project/
├── Core/
│   ├── Inc/                   # Application headers
│   └── Src/
│       ├── main.c             # Initialization, scheduler, safety and UART
│       ├── accelerometer.c    # I2C acquisition and pitch calculation
│       ├── gyroscope.c        # SPI acquisition and angular rate
│       ├── sensor_fusion.c    # Calibration and adaptive complementary filter
│       ├── pid.c              # PID calculation and output limiting
│       └── motor_controller.c # H-bridge direction and compensated PWM
├── Drivers/                  # STM32 HAL and CMSIS dependencies
├── cmake/                    # Toolchain and generated build configuration
├── CMakeLists.txt
├── CMakePresets.json
├── mci_proj.ioc              # CubeMX peripheral configuration
├── plot.py                   # Live UART visualization
├── requirements.txt         # Python plotting dependencies
└── README.md
```

The HAL handles low-level peripheral operations. Application modules expose their interfaces through corresponding headers in `Core/Inc/`. The control algorithm, sensor drivers and motor mapping are separated so that each can be tested or tuned independently.

## 4. STM32 peripheral configuration

The values below describe the **compiled firmware**, not necessarily every value saved in CubeMX.

| Configuration | Value |
| --- | --- |
| Clock source | HSE bypass, PLL x6 from 8 MHz |
| SYSCLK / HCLK | 48 MHz / 48 MHz |
| APB1 / APB2 | 24 MHz / 48 MHz |
| TIM2 and TIM4 input clock | 48 MHz (APB1 timer clock doubling) |
| TIM2 prescaler / ARR | 47 / 4999 |
| Control interval | 5 ms |
| TIM4 prescaler / ARR | 1 / 2399 |
| Motor PWM | 10 kHz, channels 1 and 2 |
| I2C1 | Accelerometer address `0x19` (7-bit), timing register `0x00201D2B` |
| SPI1 | Master, full duplex, 8-bit, mode 3 (CPOL=1, CPHA=1), 6 MHz |
| USART1 | 115200 baud, 8N1 |
| Telemetry interval | Nominal 50 ms (20 Hz) |
| NVIC priority grouping | Group 4, set during startup |
| Interrupt preemption priorities | SysTick: 0; TIM2: 1; TIM4 and USART1: 2 |

For an up-counting timer:

$$f=\frac{f_{\mathrm{TIM}}}{(PSC+1)(ARR+1)}$$

Therefore, the control frequency is:

$$f_{\mathrm{TIM2}}=\frac{48\,000\,000}{48\times5000}=200\text{ Hz}$$

and the PWM carrier frequency is:

$$f_{\mathrm{PWM}}=\frac{48\,000\,000}{2\times2400}=10\,000\text{ Hz}$$

The control loop updates PWM commands every 5 ms. TIM4 generates the PWM waveform continuously in hardware, independently of the slower control update rate.

**CubeMX reproducibility note:** `mci_proj.ioc` still specifies TIM4 prescaler 0 and older NVIC settings. The working C firmware sets prescaler 1 and explicitly overrides interrupt priorities at startup. Build the checked-in sources without regenerating them. If CubeMX regeneration is required, first synchronize the configuration and preserve the tested firmware. The saved baseline is the source of truth for the current demonstration.

## 5. Firmware execution flow

### Startup

```mermaid
flowchart TD
    A([Power on / reset]) --> B[HAL and clock initialization]
    B --> C[Initialize GPIO, I2C1, SPI1, TIM4, USART1, USB and TIM2]
    C --> D[Set interrupt priorities; start PWM with motors stopped]
    D --> E{Accelerometer configuration valid?}
    E -->|No| F[Set startup fault 1]
    E -->|Yes| G{Gyroscope identity and configuration valid?}
    G -->|No| H[Set startup fault 2]
    G -->|Yes| I[Wait 200 ms and calibrate for 2 seconds]
    I --> J{Calibration passed?}
    J -->|No| K[Set startup fault 3]
    J -->|Yes| L[Initialize PID and DWT]
    L --> M{Start TIM2 successfully?}
    M -->|No| N[Set startup fault 4]
    M -->|Yes| O[Set startup_ready; run control loop and telemetry]
    F --> P[Keep motors stopped; latch startup fault]
    H --> P
    K --> P
    N --> P
```

PID and DWT initialization also occurs on failed sensor startup, but the control timer is not started unless startup validation succeeds.

### Periodic control and background telemetry

```mermaid
flowchart TD
    A([TIM2 interrupt every 5 ms]) --> B[Capture DWT cycle count and iteration period]
    B --> C[Read accelerometer; read gyro if accelerometer is valid]
    C --> D[Latch sensor fault and stop motors on invalid readings]
    D --> E[Update fused pitch and gyro diagnostics]
    E --> F{Fall, sensor or timing fault?}
    F -->|Yes| G[Stop motors and reset PID]
    F -->|No| H[Compute PID output]
    H --> I{Elapsed cycles below 240000?}
    I -->|Yes| J[Map command to direction and PWM]
    I -->|No| K[Latch timing fault; stop motors; reset PID]
    G --> L[Publish telemetry and diagnostics]
    J --> L
    K --> L
    L --> M[Measure callback execution time; stop on overrun]
    M --> N([Return from interrupt])
    L -. Every 10 iterations: display flag .-> U[Main while loop]
    U --> V[Format CSV and transmit over USART1]
```

The balancing routine runs inside the TIM2 interrupt, rather than relying on an unpredictable `while(1)` execution interval. The main loop handles formatted UART transmission outside the time-critical control routine. Interrupt preemption lets SysTick advance even during a control callback, which is important for HAL timeout handling.

## 6. IMU acquisition and sensor fusion

### Accelerometer

`accelerometer.c` writes `0x77` to CTRL_REG1 (`0x20`) and verifies the readback. Six output bytes are read starting at `0x28` with auto-increment enabled. Each pair of bytes is combined into a signed 16-bit raw axis value. The accelerometer pitch and magnitude are calculated as:

$$\theta_a=\operatorname{atan2}(a_x,-a_z)\frac{180}{\pi}-\theta_{a,0}$$

$$A=\sqrt{a_x^2+a_y^2+a_z^2}$$

The raw angle and magnitude use the same raw axis scale; a conversion to physical acceleration units is not required for their ratio or the angle calculation.

### Gyroscope

`gyroscope.c` uses SPI mode 3 and GPIO-controlled chip select. Startup checks the sensor identity and configuration registers.

| Register | Expected value | Purpose |
| --- | --- | --- |
| WHO_AM_I (`0x0F`) | `0xD3` | Identity check |
| CTRL_REG1 (`0x20`) | `0xCF` | Enable measurement and configure data rate/bandwidth |
| CTRL_REG4 (`0x23`) | `0x90` | ±500°/s range and block data update (BDU) |
| CTRL_REG5 (`0x24`) | `0x00` | Expected default configuration |

A three-byte SPI transaction starting with `0xEA` reads the Y-axis output registers using the read and multi-byte flags. The signed result is converted to angular velocity using 0.0175°/s per count:

$$\omega_y=-0.0175\,r_y-\omega_{y,0}$$

The sign convention matches the robot's verified corrective motor direction. BDU helps prevent a sensor output pair from changing during its read.

### Startup calibration

During two seconds of stationary calibration, the firmware averages raw accelerometer angles, raw gyro rates and raw acceleration magnitudes. Calibration succeeds only if at least 100 valid samples are obtained, no invalid samples are encountered and the resulting acceleration reference is finite and positive. The fused angle starts at zero.

The robot must be held still at a consistent reference orientation. The startup angle is treated as zero; the firmware does not independently verify stillness or absolute vertical alignment.

### Adaptive complementary filter

The gyro provides a short-term prediction and the accelerometer provides a longer-term gravity reference:

$$\theta_{\mathrm{pred},k}=\theta_{k-1}+\omega_{y,k}\Delta t$$

$$g_{\mathrm{ratio}}=\frac{A}{A_0}$$

When the acceleration ratio is between 0.75 and 1.25, inclusive:

$$\theta_k=0.985\,\theta_{\mathrm{pred},k}+0.015\,\theta_{a,k}$$

Otherwise, the accelerometer correction is rejected and the estimate uses only the gyro prediction. This reduces the influence of abnormal linear acceleration and vibration on angle estimation. The nominal filter time constant is approximately 0.331 s when accelerometer corrections are accepted every 5 ms.

The magnitude check is a heuristic, not a guarantee that all accepted measurements are gravity-only. Prolonged rejection can allow gyro drift to accumulate.

## 7. PID control and motor actuation

The controller uses the difference between estimated tilt and target tilt, accumulated error, and filtered gyro rate:

$$e_k=\theta_k-\theta_{\mathrm{ref}}$$

$$I_k=\operatorname{clip}(I_{k-1}+e_k\Delta t,-50,50)$$

$$\omega_{f,k}=\omega_{f,k-1}+0.37(\omega_{y,k}-\omega_{f,k-1})$$

$$u_k=\operatorname{clip}(K_pe_k+K_iI_k+K_d\omega_{f,k},-2399,2399)$$

The derivative comes directly from the gyroscope rather than a numerical difference of successive angle estimates. The low-pass filter reduces sensitivity to high-frequency angular-rate noise. The implemented sign convention is paired with the motor wiring and must not be reversed independently.

### Final controller settings

| Parameter | Value |
| --- | --- |
| Proportional gain (Kp) | 180.0 |
| Integral gain (Ki) | 0.0 |
| Derivative gain (Kd) | 6.0 |
| Setpoint | -0.5° relative to startup calibration |
| Integral accumulation limit | ±50 degree-seconds |
| PID output limit | ±2399 PWM counts |
| Derivative LPF coefficient | 0.37 |
| Complementary filter coefficient | 0.985 |
| Fall threshold | ±45° of the estimated startup-relative angle |

The PID infrastructure supports integral action, but the final controller operates in PD mode because Ki is zero. The integral clamp therefore has no effect on the active output. The nonzero setpoint provides a small empirical balance-angle offset for the assembled robot.

### Direction-dependent PWM compensation

`Motor_SetOutput()` stops both motors for invalid commands or when the absolute command is at most 5 counts. For larger commands it selects the minimum PWM values according to direction, clamps command magnitude to 2399 and applies individual motor gains:

$$PWM_i=\left\lfloor PWM_{\min,i}+G_i|u|\frac{2399-PWM_{\min,i}}{2399}\right\rfloor$$

Each resulting PWM command is capped at 2399. The sign determines the GPIO direction pattern, while TIM4 compare registers determine motor duty cycles.

| Motor | Forward minimum | Backward minimum | Gain |
| --- | ---: | ---: | ---: |
| Right | 100 | 100 | 1.00 |
| Left | 185 | 170 | 0.95 |

This compensates for different starting friction and observed wheel-speed mismatch without changing the controller gains. It is open-loop compensation: no encoder feedback is used, and equal speed under load is not guaranteed.

## 8. Safety, debugging and real-time performance

| Mechanism | Implementation |
| --- | --- |
| Startup checks | Sensor register readback, calibration validation and timer-start status |
| Communication error handling | Check HAL status; return non-finite values on detected runtime read failure |
| Fall protection | Latch fault when estimated tilt reaches ±45° or sensor values are invalid |
| Timing protection | Reject a command if callback elapsed time reaches 240,000 cycles; stop on measured overrun |
| Motor shutdown | Clear all four direction GPIOs and both PWM compare registers; reset PID state |
| Gyro range monitoring | Track peak angular rate and count readings at or above 470°/s |
| Execution profiling | DWT cycle counter tracks callback duration, interval and late/overrun counts |

The runtime fault flags remain latched until MCU reset. Motor commands are not automatically restored when the triggering condition disappears. Reset restarts initialization and calibration.

Key debugger expressions:

| Variables | Interpretation |
| --- | --- |
| `startup_ready`, `startup_fault`, `calibration_ok` | Startup status |
| `acc_read_errors`, `gyro_read_errors` | Detected sensor transaction errors |
| `fall_detected`, `sensor_fault`, `timing_fault` | Latched shutdown reasons |
| `shared_acc_angle`, `shared_tilt_angle`, `shared_gyro_rate` | Sensor/control measurements |
| `shared_acc_g_ratio`, `acc_rejection_count` | Adaptive filter diagnostics |
| `loop_count`, `loop_max_exec_cycles`, `loop_overrun_count` | Timing diagnostics |
| `htim4.Instance->CCR1`, `htim4.Instance->CCR2` | Actual commanded PWM compare values |

At 48 MHz, the 5 ms budget is 240,000 cycles. Inter-iteration intervals above 252,000 cycles are counted as late (more than 5% above the nominal period).

The deadline protection is a software check, not an independent watchdog. A blocking sensor transfer can delay the check and leave the previous motor command active during the stall. The HAL timeout argument does not establish a hard end-to-end deadline. PWM limiting also does not provide current limiting. Keep a physical motor-power cutoff accessible during tests.

## 9. Build and run

### Firmware prerequisites

- STM32CubeMX / STM32Cube development tools with STM32CubeF3 support.
- Arm GNU embedded compiler (`arm-none-eabi-gcc`), CMake 3.22 or later, and Ninja.
- ST-LINK programming/debugging tools and appropriate USB drivers.

From the repository root:

```sh
cd MCI_Project
cmake --preset Debug
cmake --build --preset Debug
```

The configured target is `task_02`, with the expected executable at `build/Debug/task_02.elf`. Ensure the toolchain is available in PATH or use the STM32 VS Code extension's configured build environment. Program the ELF through ST-LINK. No prebuilt firmware or virtual environment is required in the current source tree.

### Operating procedure

1. Switch off motor power before flashing or halting the MCU in a debugger.
2. Power the STM32, hold the robot at a consistent reference angle and reset it.
3. Keep it still until the two-second calibration finishes (PE8 LED turns off).
4. Confirm startup succeeds and the control loop runs. Exit any halted debugging session before enabling motor power.
5. Enable the regulated motor supply with suitable current limiting. On a clear, flat surface, release the robot carefully and observe balancing.
6. Start with gentle disturbances only, keeping the supply/USB cables slack and a physical cutoff accessible. After a latched fault, remove motor power before resetting and recalibrating.

## 10. Real-time UART plotting

`plot.py` reads the following CSV stream from USART1:

```text
accelerometer_angle_deg,fused_angle_deg,pid_command_percent
```

There is no CSV header in the transmitted stream. The first angle is the offset-corrected accelerometer estimate; it is not raw ADC data. The PID percentage is the signed normalized controller command before direction-specific motor compensation, not measured wheel speed or motor current.

### Install the plotting dependencies

Python 3.12.9 was used to install the dependencies on the Windows development machine. Create the virtual environment outside the repository (or in a locally ignored directory). Example on Windows PowerShell, using an available Python installation:

```powershell
python -m venv D:\MCIProject\plotting_env
& "D:\MCIProject\plotting_env\Scripts\python.exe" -m pip install -r requirements.txt
```

Run these commands from `MCI_Project`. If Python is not in PATH, use its full executable path to create the environment. Activation is optional when calling the environment's executable directly.

List available serial ports:

```powershell
& "D:\MCIProject\plotting_env\Scripts\python.exe" -m serial.tools.list_ports -v
```

Verify data reception (motor power off):

```powershell
& "D:\MCIProject\plotting_env\Scripts\python.exe" -m serial.tools.miniterm COM4 115200
```

Exit Miniterm with `Ctrl+]` before opening the plotting script, since the serial port cannot normally be shared. Launch the plot:

```powershell
& "D:\MCIProject\plotting_env\Scripts\python.exe" plot.py COM4
```

Replace `COM4` with the detected serial port. On Linux, pass the actual device (e.g. `/dev/ttyACM0`) instead. The script defaults to `COM4` if no argument is supplied.

If the onboard ST-LINK VCP is not physically routed to USART1, use an external 3.3 V USB-to-TTL adapter (PC4 TX to adapter RX, and common ground). A detected COM port alone does not prove telemetry is reaching it.

The plot displays accelerometer angle (red), fused tilt (green) and normalized PID command (blue). Its rolling window retains 200 samples, approximately 10 seconds at the nominal 20 Hz telemetry rate. The time axis assumes a uniform 50 ms interval; it is not a measured timing trace. The script currently busy-waits for incoming data and may stop refreshing when telemetry ceases.

## 11. Development and validation results

The following results are from development/debugger tests performed before or during final tuning; they are not a new validation run of the exact tagged firmware.

| Test | Recorded observation |
| --- | --- |
| Startup calibration | 334 valid samples, 0 invalid samples; raw acceleration reference approximately 16,097 |
| Gyro register readback | `WHO_AM_I = 0xD3`, `CTRL_REG1 = 0xCF`, `CTRL_REG4 = 0x90`, `CTRL_REG5 = 0x00` |
| Normal timing test after deadline logic | Maximum measured callback execution: 44,206 cycles (0.921 ms); zero observed overruns |
| Timing budget remaining in that test | Approximately 4.079 ms (81.6% of the nominal 5 ms period) |
| Runtime sensor fault injection | Simulated accelerometer and gyro failures stopped both PWM outputs; clearing the injected failure did not clear the latch |
| Adaptive filter exercise | Abnormal acceleration caused rejection; gyro prediction continued and accelerometer correction resumed when readings were accepted |
| Independent balancing | Sustained balancing observed during tuning; an earlier trial lasted approximately 53 seconds |
| Final disturbance recovery | Some improvement reported after sensor-fusion tuning; repeatable forward/backward recovery remains unverified |

The fault-injection variables were removed from the production firmware after testing. Normal startup and normal deadline operation were checked; deliberate startup failure and forced deadline-overrun tests were deferred. The execution time above measures the instrumented callback body, not worst-case end-to-end interrupt latency.

For the final demonstration, collect real UART plots for stationary operation, manual forward/backward tilt, independent balancing and gentle disturbances. Save the actual plots or CSV evidence separately from generated caches. No final plot or disturbance-recovery dataset is included in this README because it has not yet been verified.

## 12. Extensions and future work

Implemented extensions beyond the basic balance controller include adaptive acceleration rejection, filtered gyro derivative feedback, direction-specific motor compensation, per-motor scaling, startup validation, latched shutdown and DWT-based timing diagnostics.

Future work includes:

- Improve repeatable disturbance recovery through mechanical weight distribution and controlled experiments.
- Enable and verify accelerometer BDU and sensor identity checks, if supported by the fitted accelerometer.
- Establish a reproducible absolute balance reference and investigate safe sensor-fusion resynchronization.
- Add wheel encoders and an outer speed/position feedback loop to address drift and yaw.
- Add independent watchdog protection and stronger motor current/fault monitoring.
- Synchronize the CubeMX project configuration with the tested C firmware.

## 13. Version control and reproducibility

Development changes are tracked through incremental Git commits. The `v1.0-balancing` tag preserves the working firmware baseline; the `main` branch includes a later cleanup commit that removes tracked virtual environments, editor files and caches. The root `.gitignore` prevents these files from being added again, and `requirements.txt` documents the plotting dependencies.

The cleanup does not rewrite Git history, so older commits and the original tag still contain previously tracked generated files. Use the current `main` branch for a clean checkout. STM32-specific metadata such as `.mxproject` and `.settings/` is retained for tool compatibility; local changes to these files are not required for this firmware baseline.

## 14. References

- MCI course lab manual and project requirements.
- STMicroelectronics STM32F303 reference manual (RM0316) and STM32F3 Discovery board documentation.
- STMicroelectronics LSM303DLHC and I3G4250D sensor datasheets (confirm the fitted sensor variant).
- Toshiba TB6612FNG motor driver datasheet.
- [Project source code](https://github.com/Sahilkhx103/my-project/tree/main/MCI_Project).
