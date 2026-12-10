---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-10 05:53:03 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 63 |
| CPU Cores (end) | 70 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 112 |
| Sample Rate | 1.87/sec |
| Health Score | 117% |
| Threads | 11 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 8 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (3 unique values: 63-70 cores)</summary>

```
1796899704 63
1796899709 63
1796899714 63
1796899719 63
1796899724 63
1796899729 63
1796899734 63
1796899739 65
1796899744 65
1796899749 65
1796899754 65
1796899759 65
1796899764 65
1796899769 65
1796899774 70
1796899779 70
1796899784 70
1796899789 70
1796899794 70
1796899799 70
```
</details>

---

