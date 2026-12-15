# Adaptive Gesture Recognition & Human--Machine Interface Wearable

A software-first embedded firmware project built with **Zephyr RTOS**,
designed to recognize motion gestures from IMU-like data and translate
them into application-level events.

The project is being developed and validated entirely in **QEMU** using
a synthetic IMU data source. No physical development board or IMU is
required for the current development plan.

> **Current status:** The end-to-end simulated pipeline is running:
> synthetic sensor acquisition → buffering → sliding-window processing →
> signal processing → feature extraction → gesture classification →
> event de-duplication → Zephyr message queue → HMI consumer.
>
> **BLE status:** Bluetooth Low Energy communication is not implemented.
> The current deliverable is the software-only QEMU simulation.

------------------------------------------------------------------------

## 1. Project goals

The objective is to demonstrate practical embedded firmware engineering
with Zephyr RTOS, including:

-   Multithreaded sensor acquisition and processing.
-   RTOS synchronization and inter-thread communication.
-   Sensor-data buffering and windowed processing.
-   Motion signal processing and feature extraction.
-   Rule-based gesture classification.
-   Event management and application-level HMI handling.
-   Unit testing, integration testing, debugging and performance
    validation.
-   A reproducible, hardware-independent QEMU workflow.

The project is intended as a portfolio and learning project. Synthetic
sensor data validates the software pipeline; it does **not** establish
the performance of a physical wearable or real IMU.

## 2. Development environment

  Item                Current setup
  ------------------- ----------------------------------------
  RTOS                Zephyr RTOS
  Zephyr version      `4.5.99` (`v4.5.0-5621-g9146f5a92f7b`)
  Board target        `qemu_x86/atom`
  Execution           QEMU, under WSL Ubuntu
  Build system        CMake + Ninja, invoked through `west`
  West                `1.5.0`
  Python              `3.12.3`
  CMake               `3.28.3`
  Ninja               `1.11.1`
  Sensor input        Synthetic IMU driver
  Physical hardware   Not required for the current scope

### Workspace

Development repository:

``` text
~/zephyrproject/zephyr-adaptive-gesture-wearable
```

Zephyr workspace:

``` text
~/zephyrproject/zephyr
```

## 3. Current architecture

``` text
             Synthetic IMU Driver
                      |
                      v
             Sensor Acquisition Thread
                 (50 Hz / 20 ms)
                      |
                      v
                  Ring Buffer
                      |
                      v
              Processing Thread
                      |
                      v
             Sliding Window Buffer
              (50 samples / 10 hop)
                      |
                      v
               Signal Processing
                      |
                      v
              Feature Extraction
                      |
                      v
              Gesture Classifier
                      |
                      v
              Gesture De-duplication
                      |
                      v
               HMI Event Manager
                 (Zephyr k_msgq)
                      |
                      v
                HMI Consumer Thread
                      |
                      v
             Simulated Application Action
```

### RTOS execution model

The application currently uses separate sensor acquisition, processing
and HMI consumer threads. A timer and semaphore coordinate periodic
sampling, while another synchronization mechanism signals sample
availability to the processing side. The HMI event manager uses a Zephyr
message queue to transfer fixed-size gesture events between threads.

Current thread priorities are configured with lower numeric values
representing higher Zephyr thread priority:

  Thread                 Priority
  -------------------- ----------
  Sensor acquisition            5
  Gesture processing            6
  HMI consumer                  7

Review these priorities and stack sizes during later profiling rather
than treating the current values as final production tuning.

## 4. Implemented functionality

### 4.1 Synthetic IMU driver

Location:

``` text
drivers/simulated_imu/simulated_imu.c
```

The simulated driver generates accelerometer and gyroscope samples,
including stationary periods and repeatable motion profiles.

Current synthetic profiles:

-   Wrist flick --- short X-axis gyroscope pulse.
-   Clockwise rotation --- positive Z-axis gyroscope activity.
-   Anticlockwise rotation --- negative Z-axis gyroscope activity.
-   Double movement --- two acceleration pulses.

The simulation uses a 250-sample gesture cycle. At 50 Hz, one cycle is
approximately five seconds.

Sensor units:

-   Acceleration: milli-g (`mg`).
-   Angular velocity: milli-degrees per second (`mdps`).

The stationary acceleration baseline is approximately 1000 mg on the Z
axis.

### 4.2 Sensor acquisition and RTOS synchronization

The acquisition path reads synthetic samples periodically at a 20 ms
interval (50 Hz), assigns sequence/timestamp information and places
samples into the ring buffer.

Implemented concepts:

-   Zephyr threads.
-   Kernel timer.
-   Semaphores.
-   Producer--consumer execution.
-   Sample sequence tracking.
-   Dropped-sample reporting.

### 4.3 Ring buffer

The ring buffer stores incoming IMU samples and supports transfer
between acquisition and processing activities.

The runtime output currently reports:

``` text
Processed: <count> | Dropped: 0
```

The observed QEMU run showed zero dropped samples. This is a result for
the tested simulation run, not a guarantee under every load condition.

### 4.4 Sliding-window processing

Relevant files:

``` text
app/include/gesture_window.h
app/src/gesture_window.c
```

Current configuration:

  Parameter                       Value
  ------------------------ ------------
  Window size                50 samples
  Sample interval                 20 ms
  Window duration              1 second
  Hop size                   10 samples
  Window update interval         200 ms

The window implementation supports:

-   Initial full-window detection.
-   Overlapping windows.
-   Circular overwrite.
-   Chronological sample retrieval.
-   Processing every 10 new samples after the first full window.

### 4.5 Signal processing

Location:

``` text
app/src/signal_processing.c
```

Implemented processing includes:

-   Acceleration and gyroscope magnitude calculations.
-   A moving-average filter (currently five samples).
-   Variance calculation using Welford's algorithm.
-   Dynamic acceleration relative to a simplified gravity baseline.
-   Activity detection.

A previous synthetic noise test showed variance reducing from 10,000 to
400 after filtering (96% reduction) for that test input. Expand the test
set before drawing broader conclusions about filter performance.

### 4.6 Feature extraction

Relevant files:

``` text
app/include/gesture_features.h
app/src/gesture_features.c
```

Current extracted features include:

-   Peak gyroscope magnitude.
-   Signed axis peaks.
-   Dominant gyroscope axis.
-   Z-axis rotation direction.
-   Peak dynamic acceleration.
-   Active sample count and active duration.
-   Acceleration and gyroscope activity/peak counters.
-   Estimated gesture onset/end sequence numbers and timestamps.
-   Gesture duration and minimum/maximum-duration validity.

Movement peak counters now use hysteresis-based active regions and select
the strongest sample in each region. Accepted acceleration and gyroscope
peaks must be separated by at least five samples. This is implemented for
deterministic synthetic windows, but it is not calibrated for physical
sensor noise or hardware characteristics.

### 4.7 Gesture classification

Location:

``` text
app/src/gesture_classifier.c
```

Current rule-based classes:

  -----------------------------------------------------------------------
  Gesture                             Current synthetic classification
                                      basis
  ----------------------------------- -----------------------------------
  Wrist flick                         Short-duration, high gyroscope peak

  Clockwise rotation                  Positive Z-axis gyroscope direction
                                      and sufficient activity duration

  Anticlockwise rotation              Negative Z-axis gyroscope direction
                                      and sufficient activity duration

  Double movement                     At least two acceleration activity
                                      peaks and sufficient dynamic
                                      acceleration

  No gesture                          Does not meet a gesture rule
  -----------------------------------------------------------------------

Classifier unit tests have passed for all four gesture types and the
no-gesture case.

Recorded test output:

``` text
WRIST FLICK: PASS (type=1, confidence=85%)
CLOCKWISE: PASS (type=2, confidence=90%)
ANTICLOCKWISE: PASS (type=3, confidence=90%)
DOUBLE MOVEMENT: PASS (type=4, confidence=90%)
NO GESTURE: PASS (type=0, confidence=0%)
ALL CLASSIFIER TESTS PASSED
```

These confidence values are currently rule-based scores, not
statistically calibrated probabilities.

### 4.8 Gesture de-duplication

The processing path suppresses repeated reports from overlapping
windows. It tracks the last reported gesture and requires inactive
windows before re-arming.

Current re-arm setting:

``` c
#define INACTIVE_WINDOWS_TO_REARM 2U
```

The QEMU output has demonstrated one event per detected gesture
sequence, followed by a `[GESTURE READY]` message after inactivity.

### 4.9 HMI event manager

Relevant files:

``` text
app/include/gesture_event.h
app/include/hmi_manager.h
app/src/hmi_manager.c
```

The event structure currently carries:

-   Gesture type.
-   Confidence score.
-   Timestamp in milliseconds.
-   Sample sequence number.

The manager uses:

``` c
K_MSGQ_DEFINE(
    hmi_event_queue,
    sizeof(struct gesture_event),
    HMI_EVENT_QUEUE_SIZE,
    4
);
```

The queue capacity is eight events. The processing thread publishes
events; the HMI consumer thread receives them and prints a simulated
application action.

Observed runtime evidence:

``` text
[EVENT] Gesture queued: DOUBLE MOVEMENT

[HMI EVENT RECEIVED]
Gesture: DOUBLE MOVEMENT
Confidence: 90%
Timestamp: 179030 ms
Sequence: 8949
[HMI ACTION] Executing application action
```

The same flow was also observed for wrist flick. This confirms that
event publication and consumption are integrated in the current QEMU
run.

## 5. Important source layout

The project has the following main components (some additional files may
exist):

``` text
zephyr-adaptive-gesture-wearable/
├── app/
│   ├── include/
│   │   ├── imu_data.h
│   │   ├── gesture_window.h
│   │   ├── gesture_features.h
│   │   ├── gesture_event.h
│   │   ├── gesture_classifier.h
│   │   ├── hmi_manager.h
│   │   └── ring_buffer.h
│   └── src/
│       ├── main.c
│       ├── ring_buffer.c
│       ├── gesture_window.c
│       ├── signal_processing.c
│       ├── gesture_features.c
│       ├── gesture_classifier.c
│       └── hmi_manager.c
├── drivers/
│   └── simulated_imu/
│       └── simulated_imu.c
├── tests/
├── docs/
├── simulation/
├── CMakeLists.txt
├── prj.conf
├── README.md
└── LICENSE
```

Treat this as an architectural guide; inspect the actual repository
before assuming every path or test target is present.

## 6. Build and run

Run commands from the application repository root.

### Build

``` bash
source ../.venv/bin/activate
west build -b qemu_x86/atom
```

Pristine build:

``` bash
west build -b qemu_x86/atom -p always
```

### Run in QEMU

``` bash
west build -t run
```

Bounded run for capturing logs:

``` bash
timeout 3s west build -t run
```

A timeout stopping QEMU after the requested duration is expected. The
resulting process interruption is not, by itself, evidence of a firmware
build failure.

### Useful checks

``` bash
grep -n "hmi_manager" CMakeLists.txt
grep -n "gesture_features" CMakeLists.txt
```

Use the actual test build configuration and test commands in the
repository when running unit tests; do not assume every test is built
into the main application.

Run all host-side algorithm and HMI tests:

``` bash
./tests/run_host_tests.sh
```

The script builds into `build-host-tests/` and runs the registered
CTest suite. The current suite covers feature extraction, classification,
signal processing, sliding windows, gesture de-duplication and HMI actions.

------------------------------------------------------------------------

## 7. Upcoming development walkthrough

Continue in the following order. Keep each change small, build, run the
relevant unit tests, and inspect QEMU logs before moving to the next
task.

### Milestone 1 --- Robust local-peak detection

**Status: Implemented for deterministic synthetic windows**

Inspect:

``` text
app/include/gesture_features.h
app/src/gesture_features.c
```

Replace active-region transition counting with actual local-maximum
detection.

Suggested implementation:

1.  Define separate thresholds for entering and leaving an active region
    (hysteresis).
2.  Detect a local maximum by comparing a sample's magnitude with its
    preceding and following samples.
3.  Track peak amplitude and sample index.
4.  Enforce a minimum number of samples between accepted peaks.
5.  Keep acceleration and gyroscope peak detection separate.
6.  Avoid counting one broad pulse multiple times.
7.  Define and document units for every threshold.

Start with deterministic tests using synthetic arrays. Include:

-   Flat stationary input.
-   Low-amplitude noise below threshold.
-   One isolated peak.
-   Two distinct peaks.
-   Two peaks that are too close and should merge/reject according to
    the configured separation.
-   A broad plateau.
-   Positive and negative gyroscope pulses.
-   A peak at the beginning or end of a window.

Preserve the existing public feature structure and function signatures
where practical, or update all call sites and tests together. Confirm
that the classifier still recognizes all existing synthetic gestures.

**Acceptance criteria:**

-   Noise does not create false peaks.
-   One pulse is counted once.
-   Two sufficiently separated pulses are counted as two.
-   Existing classifier tests pass.
-   The integrated QEMU run still produces the expected gesture events.

### Milestone 2 --- Gesture segmentation and event timing

**Status: Implemented for deterministic synthetic windows**

Improve how a gesture's start and end are determined.

Tasks:

-   Add explicit activity onset and release thresholds.
-   Track gesture start/end sample sequence numbers.
-   Define minimum and maximum gesture duration.
-   Prevent a long continuous movement from being split into multiple
    gestures unintentionally.
-   Improve event timestamp semantics: distinguish detection time from
    estimated gesture onset time.
-   Test gestures that cross sliding-window boundaries.

### Milestone 3 --- Classifier robustness

**Status: Implemented threshold centralization and rejection rules**

Refine the rule-based classifier after peak detection is stable.

Tasks:

-   Centralize thresholds in a configuration header.
-   Document the rationale and units for each threshold.
-   Test borderline values and ambiguous motion.
-   Add rejection rules for noisy or incomplete gestures.
-   Verify clockwise and anticlockwise direction using signed-axis
    features.
-   Test repeated gestures with different inactive gaps.
-   Keep confidence as a documented heuristic score unless a calibration
    method is implemented.

### Milestone 4 --- Unit and integration test coverage

**Status: Host CTest suite implemented for core algorithms and simulated HMI.**

Create or extend tests for:

-   Signal processing and filter boundaries.
-   Feature extraction and peak detection.
-   Gesture classification.
-   Gesture de-duplication/re-arming.
-   HMI queue send and receive.
-   Queue-full behavior and invalid event pointers.
-   End-to-end synthetic gesture sequences.

-   HMI action mapping and state updates.

Run the host test suite with:

``` text
./tests/run_host_tests.sh
```

The suite currently covers feature extraction, classification, signal
processing, sliding-window behavior, gesture deduplicator re-arming and
simulated HMI action mapping/state updates.

The Zephyr `hmi_manager` queue-full and invalid-pointer paths are not yet
directly covered by host tests; queue behavior has been exercised through
the QEMU consumer integration.

Use Zephyr's supported testing framework and the repository's existing
test layout. Keep pure algorithm tests independent of QEMU application
startup where practical.

### Milestone 5 --- RTOS reliability and resource analysis

**Status: Runtime diagnostics implemented and baseline QEMU run measured**

The application now reports:

- Dropped ring-buffer samples.
- Current and maximum ring-buffer backlog.
- HMI message-queue full events.
- Maximum sliding-window processing time.
- Initial free stack bytes for sensor, processing and HMI threads.

Observed baseline QEMU result:

- Dropped samples: 0.
- Maximum ring-buffer backlog: 1.
- Queue-full events: 0.
- Maximum window-processing report: 10 ms.
- Initial reported stack margins: 2012 free bytes per thread.

Review:

-   Thread stack usage and stack margins.
-   Thread priorities and scheduling behavior.
-   Semaphore and timer behavior.
-   Ring-buffer overflow handling.
-   Message queue full handling.
-   Worst-case processing time per window.
-   Logging overhead and its impact on timing.
-   Behavior during sustained input and bursts of events.

Add counters or diagnostics for queue-full events, ring-buffer overflow,
processing latency and maximum observed backlog where useful.

Do not claim hard real-time guarantees based only on a successful QEMU
run.

### Milestone 6 --- HMI action abstraction

**Status: Implemented simulated application actions**

Separate gesture recognition from application behavior.

Possible simulated actions:

  Gesture                  Example simulated action
  ------------------------ --------------------------
  Wrist flick              Toggle a UI state
  Clockwise rotation       Increase a value
  Anticlockwise rotation   Decrease a value
  Double movement          Confirm/select an item

Keep the action handler independent of the classifier. The classifier
should publish a semantic event; the HMI layer decides what the event
means to the application.

### Milestone 7 --- Configuration and maintainability

**Status: Central configuration header and reusable host build added**

Tasks:

-   Move tunable thresholds and queue/window sizes into a central
    configuration header or Kconfig options.
-   Check error handling and return values.
-   Remove unused variables, duplicate definitions and temporary debug
    output.
-   Use consistent naming and comments.
-   Add module-level documentation.
-   Review include dependencies and CMake source registration.
-   Keep the simulator replaceable behind a sensor abstraction.

### Milestone 8 --- Documentation and portfolio readiness

**Status: Core documentation and design notes are in place.**

This README and [`docs/design.md`](docs/design.md) document:

-   Architecture diagram.
-   Build and run instructions.
-   Supported gestures and synthetic input definitions.
-   Thread and synchronization design.
-   Unit-test instructions and results.
-   Known limitations.
-   Representative QEMU logs (screenshots remain optional).
-   Future hardware-porting notes, clearly marked as future work.

The design document describes data flow, timing assumptions, queue
behavior, error handling and future hardware-porting considerations.

## 8. Constraints and engineering boundaries

-   The current deliverable must build and run without physical
    hardware.
-   QEMU validates the software architecture and simulated data path; it
    does not validate a physical IMU driver, sensor noise
    characteristics, radio behavior or wearable power consumption.
-   Do not add physical sensor integration as a prerequisite for
    completing the current milestones.
-   Do not claim BLE communication is implemented unless a real Zephyr
    Bluetooth subsystem path and a suitable QEMU-capable test strategy
    have been implemented and verified.
-   BLE, physical IMU integration and power measurements are future work,
    not part of the current software-only demo.
-   Keep the synthetic IMU driver deterministic so tests are
    reproducible.
-   Preserve a working build after each milestone.

## 9. Definition of done

The software-only project can be considered ready for a portfolio
demonstration when:

-   A clean build succeeds for `qemu_x86/atom`.
-   The application runs repeatedly in QEMU.
-   All supported synthetic gestures are recognized correctly.
-   Noise and boundary tests demonstrate sensible peak detection.
-   Duplicate events are suppressed and re-arming works.
-   HMI events are transferred through `k_msgq` and consumed by a
    separate thread.
-   Queue-full, buffer-overflow and invalid-input paths are tested.
-   Unit and integration test results are documented.
-   Resource usage and timing limitations are documented honestly.
-   A new developer can follow the README to build, run and understand
    the project.

## 10. Next steps

The primary software milestones are implemented. Remaining portfolio
work is to capture a fresh representative QEMU log and, when available,
add a screenshot. Physical sensor integration and BLE are separate future
projects and are not required to run the simulation.

## 11. Handover instructions for the next development session / coding agent

Before changing code:

1.  Inspect the actual repository tree and current Git status.
2.  Read `main.c`, `gesture_features.h`, `gesture_features.c`,
    `gesture_classifier.h`, `gesture_classifier.c`, and the existing
    feature/classifier tests.
3.  Confirm the current build command and test commands from the
    repository.
4.  Preserve the working HMI message queue and thread integration.
5.  Start with **Milestone 1: robust local-peak detection**.
6.  Propose a short implementation plan, then make focused changes.
7.  Build and run tests after each logical change.
8.  Report modified files, test commands, actual results and any
    remaining limitations.
9.  Do not assume hardware is available; all acceptance tests must be
    runnable in the current WSL + QEMU environment.

### Suggested future work

For hardware work, first select a supported board and IMU, then replace
the deterministic simulator behind a sensor interface. Treat BLE as a
separate feature: define a GATT service and notification format, add
security and connection behavior, and validate on real BLE-capable
hardware. Do not represent these as implemented until verified.
