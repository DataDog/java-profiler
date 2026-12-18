---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 16:11:01 EST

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
| CPU Cores (start) | 46 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 94 |
| Sample Rate | 1.57/sec |
| Health Score | 98% |
| Threads | 10 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 8 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (2 unique values: 46-64 cores)</summary>

```
1797627917 46
1797627922 46
1797627927 64
1797627932 64
1797627937 64
1797627942 64
1797627947 64
1797627952 64
1797627957 64
1797627962 64
1797627967 64
1797627972 64
1797627977 64
1797627982 64
1797627987 64
1797627992 64
1797627997 64
1797628002 64
1797628007 64
1797628012 64
```
</details>

---

