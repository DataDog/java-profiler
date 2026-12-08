---
layout: default
title: musl-x64-hotspot-jdk8
---

## musl-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-08 11:30:59 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 86 |
| CPU Cores (end) | 78 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1072 |
| Sample Rate | 17.87/sec |
| Health Score | 1117% |
| Threads | 11 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1341 |
| Sample Rate | 22.35/sec |
| Health Score | 1397% |
| Threads | 14 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (5 unique values: 75-91 cores)</summary>

```
1796747091 86
1796747096 86
1796747101 91
1796747106 91
1796747111 91
1796747116 91
1796747121 78
1796747126 78
1796747131 78
1796747136 78
1796747141 78
1796747146 80
1796747151 80
1796747156 75
1796747161 75
1796747166 75
1796747171 75
1796747176 75
1796747181 75
1796747186 75
```
</details>

---

