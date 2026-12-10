---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 12:29:20 EST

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
| CPU Cores (start) | 18 |
| CPU Cores (end) | 18 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 130 |
| Sample Rate | 2.17/sec |
| Health Score | 136% |
| Threads | 12 |
| Allocations | 80 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 10 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (2 unique values: 18-20 cores)</summary>

```
1796923561 18
1796923566 18
1796923571 18
1796923576 18
1796923581 18
1796923586 18
1796923591 18
1796923596 18
1796923601 18
1796923606 18
1796923611 18
1796923616 18
1796923621 20
1796923626 20
1796923631 18
1796923636 18
1796923641 18
1796923646 18
1796923651 18
1796923656 18
```
</details>

---

