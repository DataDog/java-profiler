---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 15:20:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 66 |
| CPU Cores (end) | 77 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 115 |
| Sample Rate | 1.92/sec |
| Health Score | 120% |
| Threads | 10 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 5 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (3 unique values: 66-77 cores)</summary>

```
1797452088 66
1797452093 66
1797452099 66
1797452104 66
1797452109 66
1797452114 66
1797452119 66
1797452124 66
1797452129 75
1797452134 75
1797452139 75
1797452144 75
1797452149 75
1797452154 75
1797452159 75
1797452164 75
1797452169 75
1797452174 75
1797452179 75
1797452184 75
```
</details>

---

