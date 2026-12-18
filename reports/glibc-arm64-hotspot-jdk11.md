---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 11:24:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 49 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 97 |
| Sample Rate | 1.62/sec |
| Health Score | 101% |
| Threads | 10 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 7 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (5 unique values: 44-64 cores)</summary>

```
1797610817 49
1797610822 49
1797610827 49
1797610832 44
1797610837 44
1797610842 44
1797610847 44
1797610852 44
1797610857 54
1797610862 54
1797610867 59
1797610872 59
1797610877 59
1797610882 59
1797610887 59
1797610892 59
1797610897 59
1797610902 64
1797610907 64
1797610912 64
```
</details>

---

