---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 13:06:02 EST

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
| CPU Cores (start) | 55 |
| CPU Cores (end) | 56 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 120 |
| Sample Rate | 2.00/sec |
| Health Score | 125% |
| Threads | 9 |
| Allocations | 38 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (2 unique values: 55-56 cores)</summary>

```
1796925502 55
1796925507 55
1796925512 55
1796925517 55
1796925522 55
1796925527 55
1796925532 55
1796925537 55
1796925542 55
1796925547 55
1796925552 55
1796925557 56
1796925562 56
1796925567 56
1796925572 56
1796925577 56
1796925582 56
1796925587 56
1796925592 56
1796925597 56
```
</details>

---

