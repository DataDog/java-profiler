---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-22 14:04:58 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 33 |
| CPU Cores (end) | 45 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 115 |
| Sample Rate | 1.92/sec |
| Health Score | 120% |
| Threads | 10 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 5 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (3 unique values: 33-45 cores)</summary>

```
1797966015 33
1797966020 33
1797966025 33
1797966030 33
1797966035 36
1797966040 36
1797966045 36
1797966050 36
1797966055 36
1797966060 36
1797966065 36
1797966070 36
1797966075 36
1797966080 36
1797966085 36
1797966090 36
1797966095 36
1797966100 36
1797966105 45
1797966110 45
```
</details>

---

