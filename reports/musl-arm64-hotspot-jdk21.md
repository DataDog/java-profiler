---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-21 13:40:09 EST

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
| CPU Cores (start) | 45 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 94 |
| Sample Rate | 1.57/sec |
| Health Score | 98% |
| Threads | 8 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 10 |
| Allocations | 31 |

<details>
<summary>CPU Timeline (2 unique values: 45-47 cores)</summary>

```
1797878217 45
1797878222 45
1797878227 45
1797878232 45
1797878237 45
1797878242 45
1797878247 45
1797878252 45
1797878257 45
1797878262 45
1797878268 45
1797878273 45
1797878278 45
1797878283 47
1797878288 47
1797878293 47
1797878298 47
1797878303 47
1797878308 47
1797878313 47
```
</details>

---

