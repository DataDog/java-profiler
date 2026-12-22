---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-22 10:45:45 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 52 |
| CPU Cores (end) | 43 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 111 |
| Sample Rate | 1.85/sec |
| Health Score | 116% |
| Threads | 10 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 3 |
| Sample Rate | 0.05/sec |
| Health Score | 3% |
| Threads | 2 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (2 unique values: 43-52 cores)</summary>

```
1797954026 52
1797954031 52
1797954036 52
1797954041 52
1797954046 52
1797954051 52
1797954056 52
1797954061 52
1797954066 52
1797954071 52
1797954076 43
1797954081 43
1797954086 43
1797954091 43
1797954096 43
1797954101 43
1797954106 43
1797954111 43
1797954116 43
1797954121 43
```
</details>

---

