---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-14 19:28:26 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 98 |
| Sample Rate | 1.63/sec |
| Health Score | 102% |
| Threads | 10 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 38 |
| Sample Rate | 0.63/sec |
| Health Score | 39% |
| Threads | 12 |
| Allocations | 32 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1797294192 64
1797294197 64
1797294202 64
1797294207 64
1797294212 64
1797294217 64
1797294222 64
1797294227 64
1797294232 64
1797294237 64
1797294242 64
1797294247 64
1797294252 64
1797294257 64
1797294262 64
1797294267 64
1797294272 64
1797294277 64
1797294282 64
1797294287 64
```
</details>

---

