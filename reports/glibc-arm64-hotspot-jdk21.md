---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-15 06:22:52 EST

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
| CPU Cores (start) | 57 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 94 |
| Sample Rate | 1.57/sec |
| Health Score | 98% |
| Threads | 10 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 11 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (4 unique values: 52-57 cores)</summary>

```
1797333489 57
1797333494 55
1797333499 55
1797333504 55
1797333509 52
1797333514 52
1797333519 52
1797333524 52
1797333529 52
1797333534 52
1797333539 52
1797333544 52
1797333549 52
1797333554 52
1797333559 52
1797333564 52
1797333569 52
1797333574 52
1797333579 52
1797333584 52
```
</details>

---

