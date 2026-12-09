---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 12:36:51 EST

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
| CPU Cores (start) | 63 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 11 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 8 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (2 unique values: 54-63 cores)</summary>

```
1796837551 63
1796837556 63
1796837561 63
1796837566 63
1796837571 63
1796837576 63
1796837581 63
1796837586 63
1796837591 63
1796837596 63
1796837601 54
1796837606 54
1796837611 54
1796837616 54
1796837621 54
1796837626 54
1796837631 54
1796837636 54
1796837641 54
1796837646 54
```
</details>

---

