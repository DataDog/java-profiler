---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 11:26:45 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 83 |
| CPU Cores (end) | 79 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 68 |
| Sample Rate | 1.13/sec |
| Health Score | 71% |
| Threads | 11 |
| Allocations | 79 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 9 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (4 unique values: 66-83 cores)</summary>

```
1797006030 83
1797006035 83
1797006040 83
1797006045 83
1797006050 66
1797006055 66
1797006060 66
1797006065 66
1797006070 70
1797006075 70
1797006080 70
1797006085 70
1797006090 70
1797006095 70
1797006100 70
1797006105 70
1797006110 70
1797006115 70
1797006120 70
1797006125 70
```
</details>

---

