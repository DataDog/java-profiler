---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-02 07:49:23 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 66 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 125 |
| Sample Rate | 2.08/sec |
| Health Score | 130% |
| Threads | 10 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 6 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (3 unique values: 49-66 cores)</summary>

```
1796215511 66
1796215516 66
1796215521 49
1796215526 49
1796215531 49
1796215536 66
1796215541 66
1796215546 66
1796215551 66
1796215556 64
1796215561 64
1796215566 64
1796215571 64
1796215576 64
1796215581 64
1796215586 64
1796215591 64
1796215596 64
1796215601 64
1796215606 64
```
</details>

---

