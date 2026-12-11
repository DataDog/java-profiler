---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 12:18:46 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 70 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 135 |
| Sample Rate | 2.25/sec |
| Health Score | 141% |
| Threads | 12 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 6 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 70-85 cores)</summary>

```
1797009207 70
1797009212 70
1797009217 70
1797009222 70
1797009227 70
1797009232 70
1797009237 70
1797009242 70
1797009247 70
1797009252 73
1797009257 73
1797009262 73
1797009267 85
1797009272 85
1797009277 85
1797009282 85
1797009287 85
1797009292 85
1797009297 85
1797009302 85
```
</details>

---

