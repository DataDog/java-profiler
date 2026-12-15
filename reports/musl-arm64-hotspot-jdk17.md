---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-15 14:35:28 EST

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
| CPU Cores (start) | 23 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 10 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 7 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (3 unique values: 23-46 cores)</summary>

```
1797363081 23
1797363086 23
1797363091 23
1797363096 28
1797363101 28
1797363106 28
1797363111 28
1797363116 28
1797363121 28
1797363126 28
1797363131 28
1797363136 28
1797363141 28
1797363146 28
1797363151 28
1797363156 28
1797363161 28
1797363167 28
1797363172 28
1797363177 28
```
</details>

---

