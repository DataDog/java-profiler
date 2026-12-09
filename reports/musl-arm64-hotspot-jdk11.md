---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 17:58:14 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 29 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 102 |
| Sample Rate | 1.70/sec |
| Health Score | 106% |
| Threads | 10 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 32 |
| Sample Rate | 0.53/sec |
| Health Score | 33% |
| Threads | 11 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (3 unique values: 29-64 cores)</summary>

```
1796856820 29
1796856825 29
1796856830 29
1796856835 29
1796856840 29
1796856845 29
1796856850 29
1796856856 29
1796856861 29
1796856866 29
1796856871 59
1796856876 59
1796856881 59
1796856886 59
1796856891 64
1796856896 64
1796856901 64
1796856906 64
1796856911 64
1796856916 64
```
</details>

---

