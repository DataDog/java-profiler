---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-08 09:45:32 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 74 |
| Sample Rate | 1.23/sec |
| Health Score | 77% |
| Threads | 9 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 8 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1796740830 64
1796740835 64
1796740840 64
1796740845 64
1796740850 64
1796740855 64
1796740860 64
1796740865 64
1796740870 64
1796740875 64
1796740880 59
1796740885 59
1796740890 59
1796740895 59
1796740900 59
1796740905 59
1796740910 59
1796740915 59
1796740920 59
1796740925 59
```
</details>

---

