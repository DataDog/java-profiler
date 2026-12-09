---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 19:53:02 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 32 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 89 |
| Sample Rate | 1.48/sec |
| Health Score | 92% |
| Threads | 11 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 40 |
| Sample Rate | 0.67/sec |
| Health Score | 42% |
| Threads | 12 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (2 unique values: 30-32 cores)</summary>

```
1796777315 32
1796777320 32
1796777325 32
1796777330 32
1796777335 32
1796777340 32
1796777345 32
1796777350 32
1796777355 32
1796777360 32
1796777365 32
1796777370 32
1796777375 32
1796777380 32
1796777385 32
1796777390 32
1796777395 32
1796777400 32
1796777405 32
1796777410 32
```
</details>

---

