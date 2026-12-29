---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-29 05:14:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 23 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 76 |
| Sample Rate | 1.27/sec |
| Health Score | 79% |
| Threads | 10 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 5 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (3 unique values: 23-30 cores)</summary>

```
1798538856 30
1798538861 30
1798538866 30
1798538871 28
1798538876 28
1798538881 28
1798538886 28
1798538891 28
1798538896 28
1798538901 28
1798538906 28
1798538911 23
1798538916 23
1798538921 23
1798538926 23
1798538931 23
1798538936 23
1798538941 23
1798538946 23
1798538952 23
```
</details>

---

