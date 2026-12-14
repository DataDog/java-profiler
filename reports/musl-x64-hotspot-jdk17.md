---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-13 20:30:26 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 18 |
| CPU Cores (end) | 39 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 105 |
| Sample Rate | 1.75/sec |
| Health Score | 109% |
| Threads | 9 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 13 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (2 unique values: 18-39 cores)</summary>

```
1797211601 18
1797211606 18
1797211611 18
1797211616 18
1797211621 18
1797211626 18
1797211631 18
1797211636 18
1797211641 18
1797211646 18
1797211651 18
1797211656 18
1797211661 39
1797211666 39
1797211671 39
1797211676 39
1797211681 39
1797211686 39
1797211691 39
1797211696 39
```
</details>

---

