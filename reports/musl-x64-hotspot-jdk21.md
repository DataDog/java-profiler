---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-18 03:59:05 EST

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
| CPU Cores (start) | 56 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 119 |
| Sample Rate | 1.98/sec |
| Health Score | 124% |
| Threads | 10 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 6 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (4 unique values: 56-79 cores)</summary>

```
1797584080 56
1797584085 73
1797584090 73
1797584095 73
1797584100 73
1797584105 73
1797584110 79
1797584115 79
1797584120 79
1797584125 79
1797584130 77
1797584135 77
1797584140 77
1797584145 77
1797584150 77
1797584155 77
1797584160 77
1797584165 77
1797584170 77
1797584175 77
```
</details>

---

