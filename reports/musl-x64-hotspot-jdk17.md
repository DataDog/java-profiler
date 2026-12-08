---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 11:30:59 EST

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
| CPU Cores (start) | 62 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1215 |
| Sample Rate | 20.25/sec |
| Health Score | 1266% |
| Threads | 12 |
| Allocations | 752 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1485 |
| Sample Rate | 24.75/sec |
| Health Score | 1547% |
| Threads | 16 |
| Allocations | 756 |

<details>
<summary>CPU Timeline (2 unique values: 62-64 cores)</summary>

```
1796747226 62
1796747232 62
1796747237 62
1796747242 62
1796747247 62
1796747252 62
1796747257 62
1796747262 62
1796747267 62
1796747272 62
1796747277 62
1796747282 62
1796747287 62
1796747292 62
1796747297 62
1796747302 62
1796747307 62
1796747312 64
1796747317 64
1796747322 64
```
</details>

---

