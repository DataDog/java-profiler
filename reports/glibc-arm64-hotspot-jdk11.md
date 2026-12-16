---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 11:44:25 EST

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
| CPU Cores (start) | 19 |
| CPU Cores (end) | 19 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 107 |
| Sample Rate | 1.78/sec |
| Health Score | 111% |
| Threads | 10 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 35 |
| Sample Rate | 0.58/sec |
| Health Score | 36% |
| Threads | 8 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (2 unique values: 19-39 cores)</summary>

```
1797439091 19
1797439096 19
1797439101 19
1797439106 19
1797439111 19
1797439116 19
1797439121 19
1797439126 19
1797439131 19
1797439136 19
1797439141 19
1797439146 19
1797439151 19
1797439156 19
1797439161 19
1797439166 19
1797439171 19
1797439176 19
1797439181 19
1797439186 39
```
</details>

---

