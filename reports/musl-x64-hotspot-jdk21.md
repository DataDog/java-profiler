---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-15 06:22:56 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 54 |
| CPU Cores (end) | 61 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 129 |
| Sample Rate | 2.15/sec |
| Health Score | 134% |
| Threads | 10 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 7 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (4 unique values: 54-87 cores)</summary>

```
1797333443 54
1797333448 54
1797333453 54
1797333458 54
1797333463 54
1797333469 57
1797333474 57
1797333479 57
1797333484 57
1797333489 57
1797333494 57
1797333499 57
1797333504 57
1797333509 57
1797333514 57
1797333519 59
1797333524 59
1797333529 59
1797333534 59
1797333539 87
```
</details>

---

