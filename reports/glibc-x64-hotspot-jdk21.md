---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 06:01:24 EST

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
| CPU Cores (start) | 57 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 9 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 9 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (4 unique values: 36-57 cores)</summary>

```
1797936873 57
1797936878 57
1797936884 57
1797936889 57
1797936894 57
1797936899 57
1797936904 36
1797936909 36
1797936914 36
1797936919 36
1797936924 36
1797936929 36
1797936934 39
1797936939 39
1797936944 39
1797936949 39
1797936954 39
1797936959 39
1797936964 39
1797936969 39
```
</details>

---

