---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 11:30:32 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 27 |
| CPU Cores (end) | 24 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 140 |
| Sample Rate | 2.33/sec |
| Health Score | 146% |
| Threads | 9 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 6 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (2 unique values: 24-27 cores)</summary>

```
1797265519 27
1797265524 27
1797265529 27
1797265534 27
1797265539 27
1797265544 27
1797265549 27
1797265554 27
1797265559 27
1797265564 27
1797265569 27
1797265574 27
1797265579 27
1797265584 27
1797265589 27
1797265594 27
1797265599 27
1797265604 27
1797265609 27
1797265614 27
```
</details>

---

