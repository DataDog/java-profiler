---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 12:58:10 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 54 |
| CPU Cores (end) | 58 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 146 |
| Sample Rate | 2.43/sec |
| Health Score | 152% |
| Threads | 10 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 9 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (3 unique values: 54-58 cores)</summary>

```
1797529894 54
1797529899 54
1797529904 54
1797529909 54
1797529914 56
1797529919 56
1797529924 56
1797529929 56
1797529934 56
1797529939 56
1797529944 56
1797529949 56
1797529954 58
1797529959 58
1797529964 58
1797529969 58
1797529974 58
1797529979 58
1797529984 58
1797529989 58
```
</details>

---

