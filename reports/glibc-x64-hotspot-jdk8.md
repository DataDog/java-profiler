---
layout: default
title: glibc-x64-hotspot-jdk8
---

## glibc-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-08 11:30:58 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 62 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 935 |
| Sample Rate | 15.58/sec |
| Health Score | 974% |
| Threads | 12 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1159 |
| Sample Rate | 19.32/sec |
| Health Score | 1208% |
| Threads | 15 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (2 unique values: 62-64 cores)</summary>

```
1796747087 64
1796747092 64
1796747097 64
1796747102 64
1796747107 64
1796747112 64
1796747117 64
1796747122 64
1796747127 64
1796747132 64
1796747137 64
1796747142 64
1796747147 64
1796747152 64
1796747157 64
1796747162 64
1796747167 62
1796747172 62
1796747177 62
1796747182 62
```
</details>

---

