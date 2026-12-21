---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-21 13:40:10 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 90 |
| CPU Cores (end) | 91 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 124 |
| Sample Rate | 2.07/sec |
| Health Score | 129% |
| Threads | 10 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 7 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (4 unique values: 87-92 cores)</summary>

```
1797878220 90
1797878225 90
1797878230 90
1797878235 92
1797878240 92
1797878245 87
1797878250 87
1797878255 87
1797878260 87
1797878265 87
1797878270 89
1797878275 89
1797878280 89
1797878285 89
1797878290 89
1797878295 89
1797878300 89
1797878305 89
1797878310 89
1797878315 89
```
</details>

---

