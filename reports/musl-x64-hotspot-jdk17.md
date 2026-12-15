---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-15 10:24:58 EST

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
| CPU Cores (start) | 79 |
| CPU Cores (end) | 83 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 106 |
| Sample Rate | 1.77/sec |
| Health Score | 111% |
| Threads | 9 |
| Allocations | 44 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 6 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (4 unique values: 77-83 cores)</summary>

```
1797347903 79
1797347908 79
1797347913 79
1797347918 79
1797347923 79
1797347928 79
1797347933 79
1797347939 79
1797347944 79
1797347949 79
1797347954 79
1797347959 77
1797347964 77
1797347969 77
1797347974 77
1797347979 79
1797347984 79
1797347989 81
1797347994 81
1797347999 81
```
</details>

---

