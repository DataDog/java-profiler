---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 07:47:45 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 49 |
| CPU Cores (end) | 43 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 89 |
| Sample Rate | 1.48/sec |
| Health Score | 92% |
| Threads | 11 |
| Allocations | 51 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 6 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (3 unique values: 43-51 cores)</summary>

```
1796906619 49
1796906624 49
1796906629 51
1796906634 51
1796906639 51
1796906644 51
1796906649 51
1796906654 51
1796906659 51
1796906664 51
1796906669 51
1796906674 51
1796906679 51
1796906684 51
1796906689 51
1796906694 51
1796906699 43
1796906704 43
1796906709 43
1796906714 43
```
</details>

---

