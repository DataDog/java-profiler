---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 11:50:04 EST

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
| CPU Cores (start) | 51 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 121 |
| Sample Rate | 2.02/sec |
| Health Score | 126% |
| Threads | 10 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 37 |
| Sample Rate | 0.62/sec |
| Health Score | 39% |
| Threads | 12 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (3 unique values: 41-51 cores)</summary>

```
1796921125 51
1796921130 51
1796921135 51
1796921140 51
1796921145 51
1796921150 51
1796921155 51
1796921160 51
1796921165 51
1796921170 51
1796921175 51
1796921180 51
1796921185 51
1796921190 51
1796921195 51
1796921200 46
1796921205 46
1796921210 46
1796921215 46
1796921220 46
```
</details>

---

