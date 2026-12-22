---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 10:45:43 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 75 |
| Sample Rate | 1.25/sec |
| Health Score | 78% |
| Threads | 8 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 8 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1797954122 64
1797954127 64
1797954132 64
1797954137 64
1797954142 64
1797954147 64
1797954152 64
1797954157 64
1797954162 64
1797954167 64
1797954172 64
1797954177 64
1797954182 64
1797954187 64
1797954192 64
1797954197 64
1797954202 64
1797954207 64
1797954212 64
1797954217 64
```
</details>

---

