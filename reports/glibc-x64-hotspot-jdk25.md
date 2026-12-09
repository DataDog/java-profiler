---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 14:16:55 EST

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
| CPU Cores (start) | 81 |
| CPU Cores (end) | 63 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 69 |
| Sample Rate | 1.15/sec |
| Health Score | 72% |
| Threads | 8 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 7 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (5 unique values: 63-90 cores)</summary>

```
1796843604 81
1796843609 90
1796843614 90
1796843619 90
1796843624 90
1796843629 65
1796843634 65
1796843639 65
1796843644 63
1796843649 63
1796843654 66
1796843659 66
1796843664 66
1796843669 66
1796843674 63
1796843679 63
1796843684 63
1796843689 63
1796843694 63
1796843699 63
```
</details>

---

