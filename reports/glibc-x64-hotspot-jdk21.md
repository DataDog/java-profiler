---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-18 11:18:36 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 85 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 114 |
| Sample Rate | 1.90/sec |
| Health Score | 119% |
| Threads | 10 |
| Allocations | 50 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 9 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (5 unique values: 83-96 cores)</summary>

```
1797610497 85
1797610502 85
1797610507 85
1797610512 85
1797610517 85
1797610522 85
1797610527 85
1797610532 85
1797610537 85
1797610542 85
1797610547 83
1797610552 83
1797610557 83
1797610562 83
1797610567 83
1797610572 92
1797610577 92
1797610582 92
1797610587 92
1797610592 92
```
</details>

---

