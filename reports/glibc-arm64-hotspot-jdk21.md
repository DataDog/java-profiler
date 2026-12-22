---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 09:26:17 EST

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
| CPU Cores (start) | 41 |
| CPU Cores (end) | 39 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 89 |
| Sample Rate | 1.48/sec |
| Health Score | 92% |
| Threads | 10 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (3 unique values: 39-59 cores)</summary>

```
1797949344 41
1797949349 41
1797949354 41
1797949359 41
1797949364 41
1797949369 59
1797949374 59
1797949379 59
1797949384 39
1797949389 39
1797949394 39
1797949399 39
1797949404 39
1797949409 39
1797949414 39
1797949419 39
1797949424 39
1797949429 39
1797949434 39
1797949439 39
```
</details>

---

