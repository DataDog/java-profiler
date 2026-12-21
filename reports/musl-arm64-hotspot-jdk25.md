---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-21 12:15:39 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 18 |
| CPU Cores (end) | 43 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 72 |
| Sample Rate | 1.20/sec |
| Health Score | 75% |
| Threads | 10 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 7 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (4 unique values: 18-48 cores)</summary>

```
1797873004 18
1797873009 18
1797873014 18
1797873019 18
1797873024 18
1797873029 18
1797873034 18
1797873039 38
1797873044 38
1797873049 38
1797873054 38
1797873059 43
1797873064 43
1797873069 48
1797873074 48
1797873079 48
1797873084 48
1797873090 48
1797873095 48
1797873100 48
```
</details>

---

