---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-11 09:08:56 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 54 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 82 |
| Sample Rate | 1.37/sec |
| Health Score | 86% |
| Threads | 10 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 11 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (2 unique values: 54-59 cores)</summary>

```
1796997769 54
1796997774 59
1796997779 59
1796997784 54
1796997789 54
1796997794 54
1796997799 54
1796997804 54
1796997809 54
1796997814 54
1796997819 54
1796997824 54
1796997829 54
1796997834 54
1796997839 54
1796997844 54
1796997850 54
1796997855 54
1796997860 54
1796997865 54
```
</details>

---

