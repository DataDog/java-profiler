---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 10:49:41 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 34 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1481 |
| Sample Rate | 24.68/sec |
| Health Score | 1542% |
| Threads | 13 |
| Allocations | 842 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1830 |
| Sample Rate | 30.50/sec |
| Health Score | 1906% |
| Threads | 17 |
| Allocations | 849 |

<details>
<summary>CPU Timeline (3 unique values: 29-59 cores)</summary>

```
1796831107 34
1796831112 34
1796831117 29
1796831122 29
1796831127 29
1796831132 29
1796831137 29
1796831142 29
1796831147 29
1796831152 29
1796831157 29
1796831162 29
1796831167 29
1796831172 29
1796831177 29
1796831182 29
1796831187 29
1796831192 29
1796831197 29
1796831202 29
```
</details>

---

