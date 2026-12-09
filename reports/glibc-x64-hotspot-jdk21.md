---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 17:48:05 EST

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
| CPU Cores (start) | 42 |
| CPU Cores (end) | 79 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 105 |
| Sample Rate | 1.75/sec |
| Health Score | 109% |
| Threads | 8 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 5 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (3 unique values: 42-79 cores)</summary>

```
1796856226 42
1796856231 42
1796856236 42
1796856241 42
1796856246 42
1796856251 42
1796856256 42
1796856261 42
1796856266 42
1796856271 42
1796856276 42
1796856281 42
1796856286 42
1796856291 42
1796856296 42
1796856301 42
1796856306 51
1796856311 51
1796856316 51
1796856321 51
```
</details>

---

