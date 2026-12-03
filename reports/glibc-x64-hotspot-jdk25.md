---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-03 10:33:58 EST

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
| CPU Cores (start) | 50 |
| CPU Cores (end) | 79 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 75 |
| Sample Rate | 1.25/sec |
| Health Score | 78% |
| Threads | 12 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 8 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (4 unique values: 44-79 cores)</summary>

```
1796311642 50
1796311647 50
1796311652 50
1796311657 50
1796311662 50
1796311667 50
1796311673 44
1796311678 44
1796311683 44
1796311688 44
1796311693 44
1796311698 44
1796311703 44
1796311708 44
1796311713 44
1796311718 44
1796311723 44
1796311728 44
1796311733 51
1796311738 51
```
</details>

---

