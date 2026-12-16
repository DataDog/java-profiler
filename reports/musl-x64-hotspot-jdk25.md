---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 15:20:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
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
| CPU Samples | 69 |
| Sample Rate | 1.15/sec |
| Health Score | 72% |
| Threads | 10 |
| Allocations | 34 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 5 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (3 unique values: 66-77 cores)</summary>

```
1797452092 66
1797452097 66
1797452102 66
1797452107 66
1797452112 66
1797452117 66
1797452122 66
1797452127 66
1797452132 75
1797452137 75
1797452142 75
1797452147 75
1797452152 75
1797452157 75
1797452162 75
1797452167 75
1797452172 75
1797452177 75
1797452182 75
1797452187 75
```
</details>

---

