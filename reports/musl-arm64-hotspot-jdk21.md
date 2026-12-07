---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-07 05:57:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 97 |
| Sample Rate | 1.62/sec |
| Health Score | 101% |
| Threads | 12 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 33 |
| Sample Rate | 0.55/sec |
| Health Score | 34% |
| Threads | 14 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1796640780 59
1796640785 59
1796640790 59
1796640795 59
1796640800 59
1796640805 59
1796640810 59
1796640815 59
1796640820 59
1796640825 59
1796640830 59
1796640835 59
1796640840 59
1796640845 59
1796640850 59
1796640855 64
1796640860 64
1796640865 64
1796640870 64
1796640875 64
```
</details>

---

