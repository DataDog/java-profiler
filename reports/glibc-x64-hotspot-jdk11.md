---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 11:33:26 EST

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
| CPU Cores (start) | 54 |
| CPU Cores (end) | 90 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 127 |
| Sample Rate | 2.12/sec |
| Health Score | 132% |
| Threads | 11 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 6 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (4 unique values: 54-90 cores)</summary>

```
1797265659 54
1797265664 54
1797265669 54
1797265674 54
1797265679 58
1797265684 58
1797265689 58
1797265694 58
1797265699 58
1797265704 60
1797265709 60
1797265714 60
1797265719 60
1797265724 60
1797265729 60
1797265734 90
1797265739 90
1797265744 90
1797265749 90
1797265754 90
```
</details>

---

