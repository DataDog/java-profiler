---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 21:21:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 96 |
| Sample Rate | 1.60/sec |
| Health Score | 100% |
| Threads | 8 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 8 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797473825 30
1797473830 30
1797473835 30
1797473840 30
1797473845 30
1797473850 30
1797473855 30
1797473860 30
1797473865 30
1797473870 30
1797473875 30
1797473880 30
1797473885 30
1797473890 30
1797473895 30
1797473900 30
1797473905 30
1797473910 30
1797473915 30
1797473920 30
```
</details>

---

