---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 10:59:26 EST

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
| CPU Cores (start) | 46 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 147 |
| Sample Rate | 2.45/sec |
| Health Score | 153% |
| Threads | 12 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 44 |
| Sample Rate | 0.73/sec |
| Health Score | 46% |
| Threads | 10 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (3 unique values: 46-64 cores)</summary>

```
1797004416 46
1797004421 46
1797004426 55
1797004431 55
1797004436 55
1797004441 55
1797004446 55
1797004451 55
1797004456 55
1797004461 55
1797004466 55
1797004471 55
1797004476 55
1797004481 55
1797004486 55
1797004491 55
1797004496 55
1797004501 55
1797004506 55
1797004511 55
```
</details>

---

