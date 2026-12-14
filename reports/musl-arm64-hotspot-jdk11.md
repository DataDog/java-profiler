---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 15:49:23 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 98 |
| Sample Rate | 1.63/sec |
| Health Score | 102% |
| Threads | 10 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 7 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (3 unique values: 54-64 cores)</summary>

```
1797281162 59
1797281167 59
1797281172 54
1797281177 54
1797281182 54
1797281187 54
1797281192 54
1797281197 54
1797281202 54
1797281207 54
1797281212 54
1797281217 54
1797281222 54
1797281227 54
1797281232 54
1797281237 59
1797281242 59
1797281247 64
1797281252 64
1797281257 64
```
</details>

---

