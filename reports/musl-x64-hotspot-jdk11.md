---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 18:54:18 EST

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
| CPU Cores (start) | 84 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 127 |
| Sample Rate | 2.12/sec |
| Health Score | 132% |
| Threads | 12 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 6 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (5 unique values: 64-85 cores)</summary>

```
1797292214 84
1797292219 84
1797292224 84
1797292229 84
1797292234 84
1797292239 84
1797292244 85
1797292249 85
1797292254 85
1797292259 85
1797292264 80
1797292269 80
1797292274 80
1797292279 80
1797292284 80
1797292289 82
1797292294 82
1797292300 82
1797292305 82
1797292310 82
```
</details>

---

