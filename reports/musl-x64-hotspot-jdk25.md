---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 09:54:13 EST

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
| CPU Cores (start) | 18 |
| CPU Cores (end) | 16 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 72 |
| Sample Rate | 1.20/sec |
| Health Score | 75% |
| Threads | 9 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 8 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (2 unique values: 16-18 cores)</summary>

```
1797000580 18
1797000585 18
1797000590 18
1797000595 18
1797000600 18
1797000605 18
1797000610 18
1797000615 18
1797000620 18
1797000625 18
1797000630 18
1797000635 18
1797000640 16
1797000645 16
1797000650 16
1797000655 16
1797000660 16
1797000665 16
1797000670 16
1797000675 16
```
</details>

---

