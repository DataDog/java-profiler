---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 10:21:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 71 |
| CPU Cores (end) | 88 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 131 |
| Sample Rate | 2.18/sec |
| Health Score | 136% |
| Threads | 11 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 7 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (6 unique values: 71-88 cores)</summary>

```
1797002214 71
1797002219 71
1797002224 71
1797002229 71
1797002234 71
1797002239 71
1797002244 71
1797002249 80
1797002254 80
1797002259 82
1797002264 82
1797002269 82
1797002274 82
1797002279 84
1797002284 84
1797002289 84
1797002294 84
1797002299 84
1797002304 86
1797002309 86
```
</details>

---

