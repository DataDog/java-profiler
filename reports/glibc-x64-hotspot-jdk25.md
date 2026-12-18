---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-18 11:24:20 EST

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
| CPU Cores (start) | 71 |
| CPU Cores (end) | 69 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 92 |
| Sample Rate | 1.53/sec |
| Health Score | 96% |
| Threads | 11 |
| Allocations | 43 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 10 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (5 unique values: 65-73 cores)</summary>

```
1797610833 71
1797610838 71
1797610843 71
1797610848 71
1797610853 71
1797610858 71
1797610863 71
1797610868 73
1797610873 73
1797610878 73
1797610883 73
1797610888 73
1797610893 73
1797610898 73
1797610903 73
1797610908 65
1797610913 65
1797610918 65
1797610923 65
1797610928 65
```
</details>

---

