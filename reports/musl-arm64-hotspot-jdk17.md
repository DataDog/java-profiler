---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-16 15:20:20 EST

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
| CPU Cores (start) | 25 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 80 |
| Sample Rate | 1.33/sec |
| Health Score | 83% |
| Threads | 9 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 7 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (2 unique values: 25-30 cores)</summary>

```
1797452124 25
1797452129 25
1797452134 25
1797452139 25
1797452144 25
1797452149 25
1797452154 25
1797452159 25
1797452164 25
1797452169 25
1797452174 25
1797452179 25
1797452184 25
1797452189 25
1797452194 30
1797452199 30
1797452204 30
1797452209 30
1797452214 30
1797452219 30
```
</details>

---

