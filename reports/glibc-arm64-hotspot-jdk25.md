---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-01 05:53:54 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 96 |
| Sample Rate | 1.60/sec |
| Health Score | 100% |
| Threads | 10 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 10 |
| Allocations | 27 |

<details>
<summary>CPU Timeline (2 unique values: 47-64 cores)</summary>

```
1796122233 47
1796122238 47
1796122243 47
1796122248 47
1796122253 47
1796122258 47
1796122263 47
1796122268 47
1796122273 47
1796122278 47
1796122283 47
1796122288 47
1796122293 47
1796122298 47
1796122303 47
1796122308 47
1796122313 47
1796122318 47
1796122323 47
1796122328 47
```
</details>

---

