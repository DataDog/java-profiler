---
layout: default
title: musl-x64-openj9-jdk11
---

## musl-x64-openj9-jdk11 - ✅ PASS

**Date:** 2026-12-07 06:32:53 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | openj9 |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 57 |
| CPU Cores (end) | 31 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 541 |
| Sample Rate | 9.02/sec |
| Health Score | 564% |
| Threads | 8 |
| Allocations | 394 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 735 |
| Sample Rate | 12.25/sec |
| Health Score | 766% |
| Threads | 9 |
| Allocations | 548 |

<details>
<summary>CPU Timeline (2 unique values: 31-57 cores)</summary>

```
1796642745 57
1796642750 57
1796642755 57
1796642760 31
1796642765 31
1796642770 31
1796642775 31
1796642780 31
1796642785 31
1796642790 31
1796642795 31
1796642800 31
1796642805 31
1796642810 31
1796642815 31
1796642820 31
1796642825 31
1796642830 31
1796642835 31
1796642840 31
```
</details>

---

