---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 11:38:16 EST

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
| CPU Cores (start) | 43 |
| CPU Cores (end) | 45 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 57 |
| Sample Rate | 0.95/sec |
| Health Score | 59% |
| Threads | 10 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 8 |
| Sample Rate | 0.13/sec |
| Health Score | 8% |
| Threads | 5 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (3 unique values: 42-45 cores)</summary>

```
1796833969 43
1796833974 43
1796833979 43
1796833984 43
1796833989 43
1796833994 43
1796833999 43
1796834004 42
1796834009 42
1796834014 42
1796834019 42
1796834024 42
1796834029 42
1796834034 43
1796834039 43
1796834044 43
1796834049 43
1796834054 43
1796834059 43
1796834064 43
```
</details>

---

