---
layout: default
title: musl-x64-hotspot-jdk8
---

## musl-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-14 11:33:28 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 77 |
| CPU Cores (end) | 49 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 152 |
| Sample Rate | 2.53/sec |
| Health Score | 158% |
| Threads | 9 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 46 |
| Sample Rate | 0.77/sec |
| Health Score | 48% |
| Threads | 6 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (6 unique values: 49-77 cores)</summary>

```
1797265639 77
1797265644 75
1797265649 75
1797265654 77
1797265659 77
1797265664 60
1797265669 60
1797265674 52
1797265679 52
1797265684 52
1797265689 52
1797265694 52
1797265699 52
1797265704 52
1797265709 52
1797265714 52
1797265719 52
1797265724 52
1797265729 50
1797265734 50
```
</details>

---

