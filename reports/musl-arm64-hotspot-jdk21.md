---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 10:21:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 42 |
| CPU Cores (end) | 41 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 90 |
| Sample Rate | 1.50/sec |
| Health Score | 94% |
| Threads | 10 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 8 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 37-42 cores)</summary>

```
1797002237 42
1797002242 42
1797002247 42
1797002252 42
1797002257 42
1797002262 42
1797002267 42
1797002272 42
1797002277 42
1797002282 42
1797002287 42
1797002292 42
1797002297 42
1797002302 42
1797002307 42
1797002312 42
1797002317 37
1797002322 37
1797002327 41
1797002332 41
```
</details>

---

