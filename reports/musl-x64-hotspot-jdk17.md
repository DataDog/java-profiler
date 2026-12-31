---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-31 06:21:36 EST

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
| CPU Cores (start) | 47 |
| CPU Cores (end) | 13 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 107 |
| Sample Rate | 1.78/sec |
| Health Score | 111% |
| Threads | 8 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 6 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (4 unique values: 13-47 cores)</summary>

```
1798715787 47
1798715792 47
1798715797 47
1798715802 47
1798715807 47
1798715812 47
1798715817 47
1798715822 47
1798715827 47
1798715832 47
1798715837 47
1798715842 19
1798715847 19
1798715852 19
1798715857 19
1798715862 19
1798715867 40
1798715872 40
1798715877 40
1798715882 40
```
</details>

---

