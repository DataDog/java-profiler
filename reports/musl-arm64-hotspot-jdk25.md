---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-07 06:30:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 52 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 87 |
| Sample Rate | 1.45/sec |
| Health Score | 91% |
| Threads | 10 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 10 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (3 unique values: 52-59 cores)</summary>

```
1796642704 59
1796642709 59
1796642714 59
1796642719 54
1796642724 54
1796642730 54
1796642735 54
1796642740 54
1796642745 59
1796642750 59
1796642755 59
1796642760 59
1796642765 59
1796642770 59
1796642775 59
1796642780 59
1796642785 52
1796642790 52
1796642795 52
1796642800 52
```
</details>

---

