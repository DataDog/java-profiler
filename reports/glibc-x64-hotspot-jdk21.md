---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 16:04:46 EST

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
| CPU Cores (start) | 68 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 11 |
| Allocations | 47 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 9 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (4 unique values: 62-71 cores)</summary>

```
1796763642 68
1796763647 68
1796763652 68
1796763657 68
1796763662 68
1796763667 68
1796763672 68
1796763677 68
1796763682 68
1796763687 68
1796763692 68
1796763697 68
1796763702 68
1796763707 68
1796763712 68
1796763717 71
1796763722 71
1796763727 71
1796763732 71
1796763737 71
```
</details>

---

