---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-13 00:03:43 EST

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
| CPU Cores (start) | 37 |
| CPU Cores (end) | 39 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 81 |
| Sample Rate | 1.35/sec |
| Health Score | 84% |
| Threads | 10 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 10 |
| Sample Rate | 0.17/sec |
| Health Score | 11% |
| Threads | 7 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (2 unique values: 37-39 cores)</summary>

```
1797137972 37
1797137977 37
1797137982 37
1797137987 39
1797137992 39
1797137997 39
1797138002 39
1797138007 39
1797138012 39
1797138017 39
1797138022 39
1797138027 39
1797138032 39
1797138037 39
1797138042 39
1797138047 39
1797138052 39
1797138057 39
1797138062 39
1797138067 39
```
</details>

---

