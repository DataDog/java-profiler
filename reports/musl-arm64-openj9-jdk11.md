---
layout: default
title: musl-arm64-openj9-jdk11
---

## musl-arm64-openj9-jdk11 - ✅ PASS

**Date:** 2026-12-07 06:32:52 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | openj9 |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 110 |
| Sample Rate | 1.83/sec |
| Health Score | 114% |
| Threads | 11 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 34 |
| Sample Rate | 0.57/sec |
| Health Score | 36% |
| Threads | 10 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1796642750 64
1796642755 64
1796642760 64
1796642765 64
1796642770 64
1796642775 64
1796642780 64
1796642785 64
1796642790 64
1796642795 64
1796642800 64
1796642805 64
1796642810 64
1796642815 64
1796642820 64
1796642825 64
1796642830 64
1796642835 64
1796642840 59
1796642845 59
```
</details>

---

