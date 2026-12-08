---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 12:30:47 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 52 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1329 |
| Sample Rate | 22.15/sec |
| Health Score | 1384% |
| Threads | 15 |
| Allocations | 809 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1375 |
| Sample Rate | 22.92/sec |
| Health Score | 1432% |
| Threads | 17 |
| Allocations | 820 |

<details>
<summary>CPU Timeline (2 unique values: 52-64 cores)</summary>

```
1796750750 52
1796750755 52
1796750760 52
1796750765 52
1796750770 52
1796750775 52
1796750780 52
1796750785 52
1796750790 52
1796750795 52
1796750800 52
1796750805 52
1796750810 52
1796750815 52
1796750820 52
1796750825 64
1796750830 64
1796750835 64
1796750840 64
1796750845 64
```
</details>

---

