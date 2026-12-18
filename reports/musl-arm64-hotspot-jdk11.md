---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 21:50:20 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 93 |
| Sample Rate | 1.55/sec |
| Health Score | 97% |
| Threads | 9 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 7 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797561959 30
1797561964 30
1797561969 30
1797561974 30
1797561979 30
1797561984 30
1797561989 30
1797561994 30
1797561999 30
1797562004 30
1797562009 30
1797562014 30
1797562019 30
1797562024 30
1797562029 30
1797562034 30
1797562039 30
1797562044 30
1797562049 30
1797562054 30
```
</details>

---

