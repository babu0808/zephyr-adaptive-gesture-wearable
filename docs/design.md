# Design notes

## Scope and data flow

The current application runs without physical hardware. A deterministic
synthetic IMU source produces acceleration in milli-g (mg) and angular
velocity in milli-degrees per second (mdps). The sensor thread samples
every 20 ms, placing timestamped and sequenced samples in a mutex-protected
ring buffer. A processing thread consumes samples, maintains an overlapping
50-sample window with a 10-sample hop, extracts signal and gesture features,
classifies motion, and suppresses duplicate events. Accepted gesture events
cross a Zephyr message queue to a separate HMI thread, which maps them to
simulated application actions.

At the configured 50 Hz sample rate, each window spans 1 second and new
window evaluations are scheduled every 200 ms after the initial window.
Activity thresholds use hysteresis; gestures are accepted only within the
configured duration range. Classification confidence is a rule-based
heuristic, not a calibrated probability.

## RTOS and error behavior

- Sensor acquisition, gesture processing, and HMI handling use separate
  threads with priorities 5, 6, and 7 respectively.
- A periodic kernel timer and semaphore pace acquisition; a second
  semaphore signals that samples are available.
- The ring buffer drops the newest sample when full and counts drops.
- The HMI event queue has capacity eight. A failed nonblocking send is
  returned as an error and counted.
- Runtime diagnostics report ring backlog, drops, queue-full events,
  maximum observed window-processing time, and initial free stack bytes.
- Invalid algorithm and event pointers return errors; callers should check
  return values rather than treating failures as successful operations.

## Validation and limitations

Run `./tests/run_host_tests.sh` for the host CTest suite and use
`west build -b qemu_x86/atom` followed by `west build -t run` for the QEMU
application. QEMU results validate the software simulation only. They do
not establish physical sensor accuracy, hard real-time behavior, radio
performance, power consumption, or wearable suitability. Timing and stack
measurements should be treated as observations from the tested QEMU
configuration, not production guarantees.

## Future hardware port

Physical IMU integration should replace the simulator through a sensor
abstraction while preserving sample units, timestamps, sequence numbers,
and error reporting. BLE is not implemented. A future BLE effort needs a
BLE-capable target, a documented GATT data model, connection/security
handling, and validation with real hardware and a client.
