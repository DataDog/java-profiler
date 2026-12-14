---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-14 10:24:00 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 55 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 66 |
| Sample Rate | 1.10/sec |
| Health Score | 69% |
| Threads | 11 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 5 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (3 unique values: 54-57 cores)</summary>

```
1797261574 55
1797261579 55
1797261584 55
1797261589 55
1797261594 55
1797261599 55
1797261604 55
1797261609 55
1797261614 55
1797261619 55
1797261624 55
1797261629 55
1797261634 55
1797261639 57
1797261644 57
1797261649 57
1797261654 57
1797261659 54
1797261664 54
1797261669 54
```
</details>

---

